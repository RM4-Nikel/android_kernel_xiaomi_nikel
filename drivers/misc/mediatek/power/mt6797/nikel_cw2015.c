/*
 * nikel (Xiaomi Redmi Note 4 MTK): CellWise CW2015 fuel gauge, READ-ONLY.
 *
 * Stock binds the CW2015 at I2C bus 1, address 0x62 through the DT node
 * "mediatek,chargepump" (driver name "CW2015"). The gauge is powered by the
 * battery itself, so it keeps the battery profile and its running state that
 * stock loaded into it. This driver only READS:
 *   0x00 VERSION, 0x02/0x03 VCELL, 0x04/0x05 SOC, 0x08 CONFIG, 0x0A MODE,
 *   0x10..0x4F battery profile (cached at probe for read-only inspection).
 * It never writes a register: no profile download, no wake-up, no reset.
 *
 * nikel_cw2015_get_soc() is called by battery_meter.c (the reported SOC of
 * MediaTek's classic battery meter) and by the FG20 helpers
 * (battery_meter_fg_20.c / battery_common_fg_20.c) if that alternative
 * meter is ever selected.  It returns the gauge's percentage only when the
 * gauge is awake and reports a loaded profile; otherwise it returns an
 * error and MediaTek's own gauge percentage is used, as before.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * Adapted for this tree from the GPL-2.0 read-only driver in
 * burnutec/Redmi-Note-4-nikel-on-Lineage-Os-15.1; the DT compatible is
 * "nikel,cw2015" here because mediatek,chargepump is already claimed by
 * the LM3697 backlight driver in this kernel.
 */

#include <linux/errno.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/jiffies.h>
#include <linux/of.h>

#define CW_NAME			"nikel_cw2015"

#define CW_REG_VERSION		0x00
#define CW_REG_VCELL		0x02	/* 14 bit, 305 uV per LSB */
#define CW_REG_SOC		0x04	/* integer percent; 0x05 = 1/256 percent */
#define CW_REG_CONFIG		0x08	/* bit 1: UFG, battery profile loaded */
#define CW_REG_MODE		0x0A	/* bits 7:6 = 11: sleep */
#define CW_REG_BATINFO		0x10
#define CW_BATINFO_SIZE		64

#define CW_CONFIG_UFG		0x02
#define CW_MODE_SLEEP_MASK	0xC0

#define CW_LOG_INTERVAL		(60 * HZ)

static struct i2c_client *cw_client;
static DEFINE_MUTEX(cw_lock);
static unsigned long cw_next_log;
static int cw_last_state = -100;	/* last reason logged, to avoid repeats */

/* Nominal estimate from Nikel's 4100 mAh power profile, not learned Qmax.
 * SOC has eight fractional bits. Clamp saturated readings to 100 percent.
 */
static int cw_remaining_uah = -ENODATA;
/* The display code reads only validated samples, without additional I2C. */
static int cw_display_sample = -ENODATA;

int nikel_cw_display_sample(void)
{
	return READ_ONCE(cw_display_sample);
}

int nikel_remaining_uah(void)
{
	return READ_ONCE(cw_remaining_uah);
}

static int cw_estimate_uah(int percent, int fraction)
{
	if (percent < 0 || percent > 100 || fraction < 0 || fraction > 255)
		return -ENODATA;
	if (percent == 100)
		return 4100000;
	return ((percent * 256 + fraction) * 41000 + 128) / 256;
}

static int cw_read(u8 reg)
{
	return i2c_smbus_read_byte_data(cw_client, reg);
}

/* log why the gauge value is not used, but only when the reason changes */
static void cw_state(int state, const char *why, int val)
{
	if (state != cw_last_state) {
		pr_info(CW_NAME ": %s (0x%02x), using MediaTek gauge\n", why, val & 0xff);
		cw_last_state = state;
	}
}

/* Diagnostic only. Match Xiaomi's three coherent samples and 312/1024
 * mV scale. Never feed this value into charging or SOC decisions.
 */
static int cw_log_voltage_mv(void)
{
	int v[3], i, sample;

	for (i = 0; i < 3; i++) {
		sample = i2c_smbus_read_word_swapped(cw_client, CW_REG_VCELL);
		if (sample < 0 || sample > 0x3fff)
			return -1;
		v[i] = sample;
	}
	if (v[0] > v[1])
		swap(v[0], v[1]);
	return clamp(v[2], v[0], v[1]) * 312 / 1024;
}

int nikel_cw2015_get_soc(int *soc, int mtk_soc)
{
	int mode, config, s, s_frac, ret = -ENODEV;

	mutex_lock(&cw_lock);
	if (!cw_client)
		goto out;

	mode = cw_read(CW_REG_MODE);
	if (mode < 0) {
		cw_state(1, "MODE read failed", mode);
		ret = -EIO;
		goto out;
	}
	if ((mode & CW_MODE_SLEEP_MASK) == CW_MODE_SLEEP_MASK) {
		cw_state(2, "gauge is in sleep mode", mode);
		ret = -EAGAIN;
		goto out;
	}
	config = cw_read(CW_REG_CONFIG);
	if (config < 0 || !(config & CW_CONFIG_UFG)) {
		cw_state(3, "no battery profile loaded (CONFIG)", config);
		ret = -EINVAL;
		goto out;
	}
	s = cw_read(CW_REG_SOC);
	if (s < 0 || s > 100) {
		cw_state(4, "SOC invalid", s);
		ret = -EINVAL;
		goto out;
	}

	s_frac = cw_read(CW_REG_SOC + 1);
	/* Ignore a torn percentage if the integer changed between reads. */
	if (cw_read(CW_REG_SOC) != s)
		s_frac = -1;
	WRITE_ONCE(cw_remaining_uah, cw_estimate_uah(s, s_frac));
	WRITE_ONCE(cw_display_sample, s_frac < 0 ? -ENODATA : s);
	*soc = s;
	ret = 0;
	if (cw_last_state != 0) {
		pr_info(CW_NAME ": gauge valid, percentage now from CW2015\n");
		cw_last_state = 0;
	}

	if (time_after_eq(jiffies, cw_next_log)) {
		if (s_frac < 0)
			pr_info(CW_NAME ": soc cw=%d%% (fraction unavailable) (mtk=%d%%) vcell=%d mV\n",
				s, mtk_soc, cw_log_voltage_mv());
		else
			pr_info(CW_NAME ": soc cw=%d.%02d%% (mtk=%d%%) vcell=%d mV\n",
				s, (s_frac * 100) >> 8, mtk_soc, cw_log_voltage_mv());
		cw_next_log = jiffies + CW_LOG_INTERVAL;
	}
out:
	if (ret) {
		WRITE_ONCE(cw_remaining_uah, -ENODATA);
		WRITE_ONCE(cw_display_sample, -ENODATA);
	}
	mutex_unlock(&cw_lock);
	return ret;
}

/* Only publish a complete boot snapshot. Reading sysfs never touches I2C. */
static ssize_t boot_profile_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	const u8 *info = dev_get_drvdata(dev);

	if (!info)
		return -ENODATA;
	return scnprintf(buf, PAGE_SIZE, "%*phN\n", CW_BATINFO_SIZE, info);
}
static DEVICE_ATTR_RO(boot_profile);

static void cw_cache_profile(struct i2c_client *client)
{
	u8 *info;
	int i, v;

	info = devm_kzalloc(&client->dev, CW_BATINFO_SIZE, GFP_KERNEL);
	if (!info)
		return;
	for (i = 0; i < CW_BATINFO_SIZE; i++) {
		v = i2c_smbus_read_byte_data(client, CW_REG_BATINFO + i);
		if (v < 0) {
			dev_warn(&client->dev, "profile read failed at 0x%02x (%d)\n",
				 CW_REG_BATINFO + i, v);
			return;
		}
		info[i] = v;
	}
	i2c_set_clientdata(client, info);
	if (device_create_file(&client->dev, &dev_attr_boot_profile)) {
		i2c_set_clientdata(client, NULL);
		dev_warn(&client->dev, "boot profile unavailable\n");
	}
}

static int cw_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
	int version, config, mode;

	version = i2c_smbus_read_byte_data(client, CW_REG_VERSION);
	if (version < 0) {
		pr_err(CW_NAME ": no answer at %d-%04x (%d)\n",
		       i2c_adapter_id(client->adapter), client->addr, version);
		return -ENODEV;
	}
	config = i2c_smbus_read_byte_data(client, CW_REG_CONFIG);
	mode = i2c_smbus_read_byte_data(client, CW_REG_MODE);
	pr_info(CW_NAME ": found at %d-%04x: version 0x%02x, config 0x%02x, mode 0x%02x (read-only driver)\n",
		i2c_adapter_id(client->adapter), client->addr, version & 0xff, config & 0xff, mode & 0xff);
	cw_cache_profile(client);

	mutex_lock(&cw_lock);
	cw_client = client;
	cw_next_log = jiffies;
	mutex_unlock(&cw_lock);
	return 0;
}

static int cw_remove(struct i2c_client *client)
{
	if (i2c_get_clientdata(client)) {
		device_remove_file(&client->dev, &dev_attr_boot_profile);
		i2c_set_clientdata(client, NULL);
	}
	mutex_lock(&cw_lock);
	cw_client = NULL;
	WRITE_ONCE(cw_display_sample, -ENODATA);
	WRITE_ONCE(cw_remaining_uah, -ENODATA);
	mutex_unlock(&cw_lock);
	return 0;
}

static const struct i2c_device_id cw_id[] = { { "CW2015", 0 }, { } };
MODULE_DEVICE_TABLE(i2c, cw_id);

static const struct of_device_id cw_dt_match[] = {
	{ .compatible = "nikel,cw2015" },
	{ },
};
MODULE_DEVICE_TABLE(of, cw_dt_match);

static struct i2c_driver cw_driver = {
	.driver = {
		.name = "CW2015",
		.of_match_table = cw_dt_match,
	},
	.probe = cw_probe,
	.remove = cw_remove,
	.id_table = cw_id,
};

module_i2c_driver(cw_driver);

MODULE_DESCRIPTION("nikel CW2015 fuel gauge, read-only");
MODULE_LICENSE("GPL v2");
