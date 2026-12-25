/* SPDX-License-Identifier: GPL-2.0 */
/* Nikel Tianma NT35596 Phantom, reconstructed from stock driver.
 * Full panel command tables and timing provenance: SOURCE.md.
 * Uses Nikel LCM utility callbacks, never Hermes GPIO/KTD3116 controls.
 */
#include <linux/kernel.h>
#include <linux/string.h>
#include "lcm_drv.h"

extern char *saved_command_line;
/* One shared I2C client, registered by the retained BOE driver. */
extern int nikel_lcm_bias_write(unsigned char reg, unsigned char value);
static LCM_UTIL_FUNCS util;
static unsigned int last_brightness = 255;
struct panel_cmd { unsigned int cmd; unsigned char count; unsigned char data[64]; };
#include "nt35596-tables.h"
#define DELAY(ms) util.mdelay(ms)
#define RESET(v) util.set_reset_pin(v)

static void push(const struct panel_cmd *table, unsigned int count)
{
 unsigned int i;
 for (i = 0; i < count; ++i) {
  if (table[i].cmd == 0xfd) break;
  if (table[i].cmd == 0xfc) DELAY(table[i].count);
  else util.dsi_set_cmdq_V2(table[i].cmd, table[i].count,
                          (unsigned char *)table[i].data, 1);
 }
}
static void set_util(const LCM_UTIL_FUNCS *u) { memcpy(&util, u, sizeof(util)); }
static void get_params(LCM_PARAMS *p)
{
 int board = -1; char *id = strstr(saved_command_line, "BoardID=");
 if (id) { id += 8; get_option(&id, &board); }
 memset(p, 0, sizeof(*p));
 p->module = "tianma"; p->vendor = "tianma"; p->ic = "nt35596";
 p->info = "1080*1920"; p->physical_width = 68; p->physical_height = 121;
 p->type = LCM_TYPE_DSI; p->width = 1080; p->height = 1920;
 p->dsi.mode = BURST_VDO_MODE; p->dsi.LANE_NUM = LCM_FOUR_LANE;
 p->dsi.data_format.format = LCM_DSI_FORMAT_RGB888;
 p->dsi.PS = LCM_PACKED_PS_24BIT_RGB888;
 p->dsi.vertical_sync_active = 2; p->dsi.vertical_backporch = 4;
 p->dsi.vertical_frontporch = 22; p->dsi.vertical_active_line = 1920;
 p->dsi.horizontal_sync_active = 4; p->dsi.horizontal_active_pixel = 1080;
 p->dsi.horizontal_backporch = board == 3 ? 18 : 72;
 p->dsi.horizontal_frontporch = board == 3 ? 98 : 72;
 p->dsi.PLL_CLOCK = board == 3 ? 448 : 475;
 p->dsi.noncont_clock = 1; p->dsi.esd_check_enable = 1;
 p->dsi.customization_esd_check_enable = 0;
 pr_info("Nikel Tianma Phantom: BoardID=%d PLL=%u HBP=%u HFP=%u\n",
         board, p->dsi.PLL_CLOCK, p->dsi.horizontal_backporch, p->dsi.horizontal_frontporch);
}
static void bias_on(void)
{
 int reg, retry, ret;
 util.set_gpio_lcd_enn_bias(1); DELAY(12); util.set_gpio_lcd_enp_bias(1);
 for (reg = 0; reg < 2; ++reg) {
  for (retry = 0; retry < 3; ++retry) {
   ret = nikel_lcm_bias_write(reg, 0x0f);
   if (ret == 2) break;
   DELAY(5);
  }
  if (ret != 2) pr_err("Tianma bias reg %d failed: %d\n", reg, ret);
 }
}
static void backlight(void *handle, unsigned int level)
{
 unsigned char value = min(level, 255U);
 util.set_gpio_lcd_backlight_en(!!value);
 if (value) last_brightness = value;
 util.dsi_set_cmdq_V2(0x51, 1, &value, 1);
}
static void reset_for_init(void)
{
 bias_on(); DELAY(20); RESET(1); DELAY(10); RESET(0); DELAY(20);
 RESET(1); DELAY(20); RESET(0); DELAY(50); RESET(1); DELAY(50);
}
static void init(void)
{
 reset_for_init();
 push(init_cmds, ARRAY_SIZE(init_cmds));
}
static void suspend(void)
{
 push(suspend_cmds, ARRAY_SIZE(suspend_cmds)); RESET(0); DELAY(10);
 util.set_gpio_lcd_enn_bias(0); DELAY(12); util.set_gpio_lcd_enp_bias(0);
}
static void reset_for_resume(void)
{
 bias_on(); DELAY(15); RESET(1); DELAY(3); RESET(0); DELAY(3);
 RESET(1); DELAY(3); RESET(0); DELAY(3); RESET(1); DELAY(22);
}
static void resume(void)
{
 reset_for_resume();
 push(resume_cmds, ARRAY_SIZE(resume_cmds));
 backlight(NULL, last_brightness);
}
/* LK supplies an exact panel name; do not reset/read an unknown panel here. */
static unsigned int compare_id(void) { return 0; }
LCM_DRIVER nt35596_fhd_tianma_phantom_lcm_drv = {
 .name = "nt35596_fhd_tianma_phantom", .set_util_funcs = set_util,
 .get_params = get_params, .init = init, .suspend = suspend, .resume = resume,
 .compare_id = compare_id, .set_backlight_cmdq = backlight,
};

/* Phantom 2 uses a short factory sequence, not the Phantom gamma tables.
 * Keep CABC off and patch only the brightness byte during wakeup.
 */
static const struct panel_cmd phantom2_cmds[] = {
	{0xff, 1, {0x00}},
	{0x51, 1, {0x20}},
	{0x53, 1, {0x2c}},
	{0x55, 1, {0x00}},
	{0xff, 1, {0x01}},
	{0xfb, 1, {0x01}},
	{0x6d, 1, {0x33}},
	{0xff, 1, {0x04}},
	{0xfb, 1, {0x01}},
	{0x08, 1, {0x06}},
	{0xff, 1, {0x00}},
	{0xd3, 1, {0x06}},
	{0xd4, 1, {0x04}},
	{0x35, 1, {0x00}},
	{0x11, 0, {}},
	{0xfc, 120, {}},
	{0x29, 0, {}},
	{0xfc, 20, {}},
	{0xfd, 0, {}},
};

static void phantom2_init(void)
{
	reset_for_init();
	push(phantom2_cmds, ARRAY_SIZE(phantom2_cmds));
}

static void phantom2_resume(void)
{
	unsigned char level = min(last_brightness, 0x20U);

	reset_for_resume();
	push(phantom2_cmds, 1);
	util.dsi_set_cmdq_V2(0x51, 1, &level, 1);
	push(phantom2_cmds + 2, ARRAY_SIZE(phantom2_cmds) - 2);
	backlight(NULL, last_brightness);
}

LCM_DRIVER nt35596_fhd_tianma_phantom_2_lcm_drv = {
	.name = "nt35596_fhd_tianma_phantom_2",
	.set_util_funcs = set_util,
	.get_params = get_params,
	.init = phantom2_init,
	.suspend = suspend,
	.resume = phantom2_resume,
	.compare_id = compare_id,
	.set_backlight_cmdq = backlight,
};
