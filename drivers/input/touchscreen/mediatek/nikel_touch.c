// SPDX-License-Identifier: GPL-2.0
/* Alternate Nikel touch panels. Keep the module's factory configuration. */
#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/input/mt.h>
#include <linux/of_irq.h>
#include <asm/unaligned.h>
#include "tpd.h"

#define MAX_TOUCH 10
#define GT_DATA 0x814e

extern void tpd_gpio_enable_regulator_output(int en);
extern int tpd_register_flag;

struct nikel_touch {
	struct i2c_client *client;
	int irq;
	bool goodix;
	u16 t5;
	u8 msg_size, key_id, first_contact, contacts;
	u16 xmax, ymax;
	unsigned int trigger;
	int (*report)(struct nikel_touch *);
};

/* MTK TPD selects a single driver during platform probe. */
static struct nikel_touch *active;

static int panel_read(struct nikel_touch *ts, u16 reg, u8 *buf, int len)
{
	u8 addr[2];
	struct i2c_msg msg[] = {
		{ .addr = ts->client->addr, .len = 2, .buf = addr },
		{ .addr = ts->client->addr, .flags = I2C_M_RD, .len = len, .buf = buf },
	};
	int ret;

	if (ts->goodix)
		put_unaligned_be16(reg, addr);
	else
		put_unaligned_le16(reg, addr);
	ret = i2c_transfer(ts->client->adapter, msg, 2);
	return ret == 2 ? 0 : (ret < 0 ? ret : -EIO);
}

static void panel_reset(struct nikel_touch *ts)
{
	tpd_gpio_output(0, 0);
	msleep(20);
	if (ts->goodix) {
		/* INT low during reset selects 0x5d, not 0x14. */
		tpd_gpio_output(1, 0);
		msleep(2);
	} else {
		tpd_gpio_as_int(1);
	}
	tpd_gpio_output(0, 1);
	msleep(100);
	tpd_gpio_as_int(1);
	msleep(100);
}

static void keys(u8 mask)
{
	input_report_key(tpd->dev, KEY_MENU, mask & 1);
	input_report_key(tpd->dev, KEY_HOMEPAGE, !!(mask & 2));
	input_report_key(tpd->dev, KEY_BACK, !!(mask & 4));
}

static void sync_frame(void)
{
	input_mt_sync_frame(tpd->dev);
	input_mt_report_pointer_emulation(tpd->dev, false);
	input_sync(tpd->dev);
}

static void release_all(void)
{
	int i;

	for (i = 0; i < MAX_TOUCH; i++) {
		input_mt_slot(tpd->dev, i);
		input_mt_report_slot_state(tpd->dev, MT_TOOL_FINGER, false);
	}
	keys(0);
	sync_frame();
}

static void point(struct nikel_touch *ts, int slot, bool down, u16 x, u16 y)
{
	input_mt_slot(tpd->dev, slot);
	input_mt_report_slot_state(tpd->dev, MT_TOOL_FINGER, down);
	if (down) {
		input_report_abs(tpd->dev, ABS_MT_POSITION_X,
			min(x, ts->xmax) * (TPD_RES_X - 1) / ts->xmax);
		input_report_abs(tpd->dev, ABS_MT_POSITION_Y,
			min(y, ts->ymax) * (TPD_RES_Y - 1) / ts->ymax);
		input_report_abs(tpd->dev, ABS_MT_TOUCH_MAJOR, 1);
	}
}

static int gt_report(struct nikel_touch *ts)
{
	u8 status, data[8 * MAX_TOUCH + 1], ack[] = { 0x81, 0x4e, 0 };
	unsigned int used = 0;
	int i, n, ret;

	ret = panel_read(ts, GT_DATA, &status, 1);
	if (ret || !(status & BIT(7)))
		return ret;
	n = status & 15;
	if (n > MAX_TOUCH) {
		ret = -EPROTO;
		goto out;
	}
	ret = panel_read(ts, GT_DATA + 1, data, n * 8 + 1);
	if (ret)
		goto out;
	for (i = 0; i < n; i++) {
		int id = data[i * 8] & 15;

		if (id >= MAX_TOUCH || (used & BIT(id))) {
			ret = -EPROTO;
			goto out;
		}
		used |= BIT(id);
	}
	for (i = 0; i < n; i++) {
		u8 *p = data + i * 8;

		point(ts, p[0] & 15, true, get_unaligned_le16(p + 1),
		      get_unaligned_le16(p + 3));
	}
	for (i = 0; i < MAX_TOUCH; i++)
		if (!(used & BIT(i)))
			point(ts, i, false, 0, 0);
	keys(data[n * 8]);
	sync_frame();
out:
	if (i2c_master_send(ts->client, ack, sizeof(ack)) != sizeof(ack))
		return -EIO;
	return ret;
}

static int gt_detect(struct nikel_touch *ts)
{
	static const unsigned int trig[] = { IRQF_TRIGGER_RISING, IRQF_TRIGGER_FALLING,
					     IRQF_TRIGGER_LOW, IRQF_TRIGGER_HIGH };
	u8 id[4], cfg[7];

	if (panel_read(ts, 0x8140, id, sizeof(id)) || memcmp(id, "915", 3) ||
	    (id[3] && id[3] != 'L') || panel_read(ts, 0x8047, cfg, sizeof(cfg)))
		return -ENODEV;
	ts->xmax = get_unaligned_le16(cfg + 1);
	ts->ymax = get_unaligned_le16(cfg + 3);
	if (!ts->xmax || !ts->ymax || !(cfg[5] & 15) || (cfg[5] & 15) > MAX_TOUCH)
		return -EINVAL;
	ts->xmax--;
	ts->ymax--;
	if (!ts->xmax || !ts->ymax)
		return -EINVAL;
	ts->trigger = trig[cfg[6] & 3];
	ts->report = gt_report;
	return 0;
}

/* maXTouch T5 queue, T15 keys and T100 contacts. No config/flash writes. */
static u32 mxt_crc(const u8 *data, int len)
{
	u32 crc = 0;
	int i;

	for (i = 0; i < len; i += 2) {
		crc = (crc << 1) ^ data[i];
		if (i + 1 < len)
			crc ^= data[i + 1] << 8;
		if (crc & BIT(24))
			crc ^= 0x80001b;
	}
	return crc & 0xffffff;
}

static int mxt_report(struct nikel_touch *ts)
{
	u8 msg[64];
	int i, slot, ret;

	/* Bound the queue drain even if CHG is stuck asserted. */
	for (i = 0; i < 64; i++) {
		ret = panel_read(ts, ts->t5, msg, ts->msg_size);
		if (ret)
			return ret;
		if (msg[0] == 0xff)
			break;
		if (ts->key_id && msg[0] == ts->key_id) {
			keys(msg[2]);
			continue;
		}
		/* T100 reserves two reports for screen status. */
		slot = (int)msg[0] - ts->first_contact;
		if (slot < 0 || slot >= ts->contacts)
			continue;
		point(ts, slot, (msg[1] & BIT(7)) && (msg[1] & 0x70) != 0x60,
		      get_unaligned_le16(msg + 2), get_unaligned_le16(msg + 4));
	}
	sync_frame();
	return 0;
}

static int mxt_detect(struct nikel_touch *ts)
{
	u8 info[7], cfg[26], *table;
	unsigned int count, i, len, next = 1, t100 = 0, crc;
	int ret;

	ret = panel_read(ts, 0, info, sizeof(info));
	if (ret)
		return ret;
	count = info[6];
	if (!count || count > 128)
		return -ENODEV;
	len = sizeof(info) + count * 6;
	table = devm_kmalloc(&ts->client->dev, len + 3, GFP_KERNEL);
	if (!table)
		return -ENOMEM;
	for (i = 0; i < len + 3; i += 32) {
		ret = panel_read(ts, i, table + i, min(32U, len + 3 - i));
		if (ret)
			return ret;
	}
	crc = get_unaligned_le16(table + len) | (table[len + 2] << 16);
	if (!crc || memcmp(info, table, sizeof(info)) || mxt_crc(table, len) != crc)
		return -EBADMSG;
	for (i = 0; i < count; i++) {
		u8 *obj = table + 7 + i * 6;
		unsigned int addr = get_unaligned_le16(obj + 1);
		unsigned int size = obj[3] + 1, instances = obj[4] + 1;
		unsigned int reports = instances * obj[5];

		if (addr < len + 3 || addr + size * instances > 65536 ||
		    next + reports > 255)
			return -EINVAL;
		switch (obj[0]) {
		case 5:
			/* T5's final CRC byte is not transmitted in normal mode. */
			if (size < 7 || size > 65 || ts->t5)
				return -EINVAL;
			ts->t5 = addr;
			ts->msg_size = size - 1;
			break;
		case 15:
			if (reports)
				ts->key_id = next;
			break;
		case 100:
			if (size < sizeof(cfg) || instances != 1 || reports < 3 ||
			    reports > MAX_TOUCH + 2 || t100)
				return -EINVAL;
			t100 = addr;
			ts->first_contact = next + 2;
			ts->contacts = reports - 2;
			break;
		}
		next += reports;
	}
	if (!t100 || !ts->t5)
		return -ENODEV;
	ret = panel_read(ts, t100, cfg, sizeof(cfg));
	if (ret)
		return ret;
	ts->xmax = get_unaligned_le16(cfg + 13) ?: 1023;
	ts->ymax = get_unaligned_le16(cfg + 24) ?: 1023;
	if (cfg[1] & BIT(5))
		swap(ts->xmax, ts->ymax);
	ts->trigger = IRQF_TRIGGER_LOW;
	ts->report = mxt_report;
	return 0;
}

static irqreturn_t panel_irq(int irq, void *arg)
{
	struct nikel_touch *ts = arg;

	if (!tpd_register_flag)
		return IRQ_HANDLED;
	if (ts->report(ts)) {
		release_all();
		dev_warn_ratelimited(&ts->client->dev, "touch report failed\n");
		msleep(20);
	}
	return IRQ_HANDLED;
}

static int panel_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
	struct nikel_touch *ts;
	int ret;

	if (active || tpd_load_status || client->adapter->nr != 4)
		return -ENODEV;
	ts = devm_kzalloc(&client->dev, sizeof(*ts), GFP_KERNEL);
	if (!ts)
		return -ENOMEM;
	ts->client = client;
	ts->goodix = client->addr == 0x5d;
	tpd_gpio_enable_regulator_output(1);
	panel_reset(ts);
	ret = ts->goodix ? gt_detect(ts) : mxt_detect(ts);
	if (ret)
		return ret;
	ts->irq = irq_of_parse_and_map(tpd->tpd_dev->of_node, 0);
	if (!ts->irq)
		return -EINVAL;
	ret = input_mt_init_slots(tpd->dev, MAX_TOUCH, INPUT_MT_DIRECT);
	if (ret)
		return ret;
	input_set_capability(tpd->dev, EV_KEY, KEY_MENU);
	input_set_capability(tpd->dev, EV_KEY, KEY_HOMEPAGE);
	input_set_capability(tpd->dev, EV_KEY, KEY_BACK);
	ret = devm_request_threaded_irq(&client->dev, ts->irq, NULL, panel_irq,
					IRQF_ONESHOT | ts->trigger, dev_name(&client->dev), ts);
	if (ret)
		return ret;
	active = ts;
	tpd_type_cap = 1;
	tpd_load_status = 1;
	dev_info(&client->dev, "Nikel touch selected at 0x%02x\n", client->addr);
	return 0;
}

static const struct of_device_id panel_of[] = {
	{ .compatible = "mediatek,atmel_cap_touch" },
	{ .compatible = "mediatek,gt_cap_touch" },
	{}
};
static const struct i2c_device_id panel_ids[] = {
	{ "atmel_cap_touch", 0 },
	{ "gt_cap_touch", 0 },
	{}
};
static struct i2c_driver panel_driver = {
	.driver = { .name = "nikel-touch", .of_match_table = panel_of },
	.id_table = panel_ids,
	.probe = panel_probe,
};

static int panel_start(void)
{
	int ret = i2c_add_driver(&panel_driver);

	if (!ret && !active) {
		i2c_del_driver(&panel_driver);
		return -ENODEV;
	}
	if (!ret && tpd_dts_data.use_tpd_button)
		tpd_button_setting(tpd_dts_data.tpd_key_num, tpd_dts_data.tpd_key_local,
				   tpd_dts_data.tpd_key_dim_local);
	return ret;
}

static void panel_suspend(struct device *dev)
{
	disable_irq(active->irq);
	release_all();
	tpd_gpio_output(0, 0);
}

static void panel_resume(struct device *dev)
{
	panel_reset(active);
	enable_irq(active->irq);
}

static struct tpd_driver_t panel_tpd = {
	.tpd_device_name = "nikel-touch",
	.tpd_local_init = panel_start,
	.suspend = panel_suspend,
	.resume = panel_resume,
};

static int __init panel_init(void)
{
	return tpd_driver_add(&panel_tpd);
}
module_init(panel_init);
