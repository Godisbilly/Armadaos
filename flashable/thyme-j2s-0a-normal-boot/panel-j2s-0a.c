// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 FIXME
// Generated with linux-mdss-dsi-panel-driver-generator from vendor device tree:
//   Copyright (c) 2013, The Linux Foundation. All rights reserved. (FIXME)

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/gpio/driver.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/regulator/consumer.h>

#include <video/mipi_display.h>

#include <drm/display/drm_dsc.h>
#include <drm/display/drm_dsc_helper.h>
#include <drm/drm_crtc.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

struct j2s_mp_42_02_0a_dsc {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct drm_dsc_config dsc;
	struct regulator_bulk_data *supplies;
	struct gpio_desc *reset_gpio;
	/* Serialize brightness transfers with reset, init and power-off. */
	struct mutex lock;
	bool prepared;
	bool te_sampled;
	u16 brightness;
};

static const struct regulator_bulk_data j2s_mp_42_02_0a_dsc_supplies[] = {
	{ .supply = "vddio" },
	{ .supply = "vci" },
};

static inline
struct j2s_mp_42_02_0a_dsc *to_j2s_mp_42_02_0a_dsc(struct drm_panel *panel)
{
	return container_of(panel, struct j2s_mp_42_02_0a_dsc, panel);
}

static void j2s_mp_42_02_0a_dsc_reset(struct j2s_mp_42_02_0a_dsc *ctx)
{
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	usleep_range(1000, 2000);
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	usleep_range(1000, 2000);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	usleep_range(10000, 11000);
}

/* Temporary observation only: do not feed read status into the write sequence. */
static void thyme_observe(struct j2s_mp_42_02_0a_dsc *ctx, const char *stage)
{
	u8 power = 0xff;
	ssize_t n = mipi_dsi_dcs_read(ctx->dsi, MIPI_DCS_GET_POWER_MODE, &power, 1);
	dev_info(&ctx->dsi->dev, "thyme-wake stage=%s len=%zd power=%02x\n",
		 stage, n, power);
}

struct j2s_cmd {
	u8 dtype;
	u8 len;
	u8 payload[20];
};

/*
 * Send one vendor command group as a single command-DMA burst.
 * All records except the last carry MIPI_DSI_MSG_CHAIN so the msm
 * DSI host stages them in the command buffer and kicks the DMA
 * engine once, matching downstream last_command=0 grouping.
 */
static int j2s_send_group(struct j2s_mp_42_02_0a_dsc *ctx,
			  const struct j2s_cmd *cmds, unsigned int num)
{
	unsigned int i;

	for (i = 0; i < num; i++) {
		struct mipi_dsi_msg msg = {
			.type = cmds[i].dtype,
			.flags = MIPI_DSI_MSG_USE_LPM |
				 (i + 1 < num ? MIPI_DSI_MSG_CHAIN : 0),
			.tx_len = cmds[i].len,
			.tx_buf = cmds[i].payload,
		};
		int ret = ctx->dsi->host->ops->transfer(ctx->dsi->host, &msg);

		if (ret < 0)
			return ret;
	}

	return 0;
}

static int j2s_mp_42_02_0a_dsc_on(struct j2s_mp_42_02_0a_dsc *ctx)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

#include "thyme-0b-boot-on.inc"

	return dsi_ctx.accum_err;
}

static int j2s_mp_42_02_0a_dsc_off(struct j2s_mp_42_02_0a_dsc *ctx)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	mipi_dsi_dcs_set_display_off_multi(&dsi_ctx);
	mipi_dsi_dcs_enter_sleep_mode_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 120);

	return dsi_ctx.accum_err;
}

/* Diagnostic only: sample the TLMM input without requesting or remuxing it. */
static void thyme_sample_te(struct device *dev)
{
	struct gpio_device *chip = gpio_device_find_by_label("f100000.pinctrl");
	struct gpio_desc *te;
	u64 start, now, last = 0, first = 0, gap = 0;
	int prev = -1, high = 0, low = 0, rises = 0, v;

	if (!chip)
		goto unavailable;
	te = gpio_device_get_desc(chip, 66);
	if (IS_ERR_OR_NULL(te) || gpiod_cansleep(te)) {
		gpio_device_put(chip);
		goto unavailable;
	}
	start = ktime_get_ns();
	do {
		v = gpiod_get_raw_value(te);
		now = ktime_get_ns();
		if (v < 0)
			break;
		if (last)
			gap = max(gap, now - last);
		last = now;
		if (v && prev == 0) {
			if (!rises)
				first = now;
			rises++;
		}
		high += !!v;
		low += !v;
		prev = v;
		usleep_range(180, 300);
	} while (ktime_get_ns() - start < 28000000ULL);
	gpio_device_put(chip);
	dev_info(dev, "thyme-te pre-kick ns=%llu first_rise_ns=%llu rises=%d high=%d low=%d maxgap_ns=%llu rc=%d\n",
		 start, first, rises, high, low, gap, v < 0 ? v : 0);
	return;
unavailable:
	dev_warn(dev, "thyme-te: input unavailable\n");
	msleep(28);
}

static int thyme_init_sleeping_panel(struct mipi_dsi_device *dsi)
{
	/* Firmware packet types matter: some two-byte payloads are long writes. */
	static const struct { u8 type, len, data[30]; } seq[] = {
#include "j2s-0a-xbl.inc"
	};
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(seq); i++) {
		struct mipi_dsi_msg msg = {
			.channel = dsi->channel, .type = seq[i].type,
			.flags = MIPI_DSI_MSG_USE_LPM,
			.tx_buf = seq[i].data, .tx_len = seq[i].len,
		};
		ssize_t n;

		if (seq[i].type == 0xff) {
			msleep(seq[i].data[0]);
			continue;
		}
		n = dsi->host->ops->transfer(dsi->host, &msg);
		if (n < 0) {
			dev_err(&dsi->dev, "J2S 0A firmware record %u failed: %zd\n", i, n);
			return n;
		}
	}
	return 0;
}

static int j2s_mp_42_02_0a_dsc_prepare(struct drm_panel *panel)
{
	struct j2s_mp_42_02_0a_dsc *ctx = to_j2s_mp_42_02_0a_dsc(panel);

	mutex_lock(&ctx->lock);
	/* Sample during the existing settling interval, only on first prepare. */
	if (!ctx->te_sampled) {
		ctx->te_sampled = true;
		thyme_sample_te(panel->dev);
	} else {
		msleep(28);
	}
	ctx->prepared = true;
	mutex_unlock(&ctx->lock);
	return 0;
}

static int j2s_mp_42_02_0a_dsc_unprepare(struct drm_panel *panel)
{
	struct j2s_mp_42_02_0a_dsc *ctx = to_j2s_mp_42_02_0a_dsc(panel);

	mutex_lock(&ctx->lock);
	/*
	 * Inherit mode: never touch the panel. Sending display-off /
	 * sleep-in here would destroy the bootloader-established state
	 * that prepare() deliberately adopts, and nothing would bring
	 * the panel back. DPMS off only stops scanout; the panel keeps
	 * its inherited configuration.
	 */
	ctx->prepared = false;
	mutex_unlock(&ctx->lock);
	return 0;
}

/* 60 Hz: hfp16/hbp8/hpw8, vbp560/vfp600/vpw32 (vtotal 3532) */
static const struct drm_display_mode j2s_mp_42_02_0a_dsc_mode_60 = {
	.clock = 1112 * 3532 * 60 / 1000,
	.hdisplay = 1080,
	.hsync_start = 1080 + 16,
	.hsync_end = 1080 + 16 + 8,
	.htotal = 1080 + 16 + 8 + 8,
	.vdisplay = 2340,
	.vsync_start = 2340 + 600,
	.vsync_end = 2340 + 600 + 32,
	.vtotal = 2340 + 600 + 32 + 560,
	.width_mm = 71,
	.height_mm = 154,
	.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
};

static int j2s_mp_42_02_0a_dsc_get_modes(struct drm_panel *panel,
					 struct drm_connector *connector)
{
	struct drm_display_mode *mode;

	mode = drm_mode_duplicate(connector->dev, &j2s_mp_42_02_0a_dsc_mode_60);
	if (!mode)
		return 0;
	drm_mode_set_name(mode);
	drm_mode_probed_add(connector, mode);

	connector->display_info.width_mm = 71;
	connector->display_info.height_mm = 154;

	return 1;
}

static const struct drm_panel_funcs j2s_mp_42_02_0a_dsc_panel_funcs = {
	.prepare = j2s_mp_42_02_0a_dsc_prepare,
	.unprepare = j2s_mp_42_02_0a_dsc_unprepare,
	.get_modes = j2s_mp_42_02_0a_dsc_get_modes,
};

static int j2s_mp_42_02_0a_dsc_bl_update_status(struct backlight_device *bl)
{
	struct j2s_mp_42_02_0a_dsc *ctx = bl_get_data(bl);
	u16 brightness = backlight_get_brightness(bl);
	int ret = 0;

	mutex_lock(&ctx->lock);
	/* DRM replays the requested brightness when the panel is enabled. */
	if (!ctx->prepared)
		goto unlock;

	/* Keep control commands in LP mode, as in the panel's vendor setup. */
	ret = mipi_dsi_dcs_set_display_brightness_large(ctx->dsi, brightness);
	if (!ret)
		ctx->brightness = brightness;

unlock:
	mutex_unlock(&ctx->lock);
	return ret;
}

static int j2s_mp_42_02_0a_dsc_bl_get_brightness(struct backlight_device *bl)
{
	struct j2s_mp_42_02_0a_dsc *ctx = bl_get_data(bl);
	u16 brightness;

	/* Avoid a BTA/read transaction on the active command-mode DSC link. */
	mutex_lock(&ctx->lock);
	brightness = ctx->brightness;
	mutex_unlock(&ctx->lock);
	return brightness;
}

static const struct backlight_ops j2s_mp_42_02_0a_dsc_bl_ops = {
	.update_status = j2s_mp_42_02_0a_dsc_bl_update_status,
	.get_brightness = j2s_mp_42_02_0a_dsc_bl_get_brightness,
};

static struct backlight_device *
j2s_mp_42_02_0a_dsc_create_backlight(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	const struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.brightness = 536,
		.max_brightness = 2047,
	};

	return devm_backlight_device_register(dev, dev_name(dev), dev,
					      mipi_dsi_get_drvdata(dsi),
					      &j2s_mp_42_02_0a_dsc_bl_ops, &props);
}

static int j2s_mp_42_02_0a_dsc_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct j2s_mp_42_02_0a_dsc *ctx;
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct j2s_mp_42_02_0a_dsc, panel,
				   &j2s_mp_42_02_0a_dsc_panel_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	mutex_init(&ctx->lock);

	ret = devm_regulator_bulk_get_const(dev,
					    ARRAY_SIZE(j2s_mp_42_02_0a_dsc_supplies),
					    j2s_mp_42_02_0a_dsc_supplies,
					    &ctx->supplies);
	if (ret < 0) {
		dev_err(dev, "Failed to get regulators: %d\n", ret);
		return ret;
	}

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_ASIS);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio),
				     "Failed to get reset-gpios\n");

	ctx->dsi = dsi;
	mipi_dsi_set_drvdata(dsi, ctx);

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	/*
	 * This is a COMMAND mode panel (vendor DT: qcom,mdss-dsi-panel-type =
	 * "dsi_cmd_mode"). It must not carry any MIPI_DSI_MODE_VIDEO* flag:
	 * the msm DSI host branches on MIPI_DSI_MODE_VIDEO when programming
	 * itself (dsi_timing_setup()) and would then generate a video stream
	 * instead of command-mode frames - the DDIC would never be fed.
	 *
	 * The vendor DT's qcom,mdss-dsi-traffic-mode = "burst_mode" is
	 * meaningless for a command mode panel and must not be translated
	 * into MIPI_DSI_MODE_VIDEO_BURST.
	 */
	dsi->mode_flags = MIPI_DSI_CLOCK_NON_CONTINUOUS | MIPI_DSI_MODE_LPM;

	ctx->panel.prepare_prev_first = true;

	ctx->panel.backlight = j2s_mp_42_02_0a_dsc_create_backlight(dsi);
	if (IS_ERR(ctx->panel.backlight))
		return dev_err_probe(dev, PTR_ERR(ctx->panel.backlight),
				     "Failed to create backlight\n");

	drm_panel_add(&ctx->panel);

	/* This panel only supports DSC; unconditionally enable it */
	dsi->dsc = &ctx->dsc;

	ctx->dsc.dsc_version_major = 1;
	ctx->dsc.dsc_version_minor = 1;

	/* TWRP/vendor-kernel 0A stream: two 540-pixel DSC slices per packet. */
	dsi->dsc_slice_per_pkt = 2;

	ctx->dsc.slice_height = 12;
	ctx->dsc.slice_width = 540;
	WARN_ON(1080 % ctx->dsc.slice_width);
	ctx->dsc.slice_count = 1080 / ctx->dsc.slice_width;
	ctx->dsc.pic_width = 1080;
	ctx->dsc.pic_height = 2340;
	ctx->dsc.bits_per_component = 10;
	ctx->dsc.bits_per_pixel = 8 << 4; /* 4 fractional bits */
	ctx->dsc.block_pred_enable = true;

	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		drm_panel_remove(&ctx->panel);
		return dev_err_probe(dev, ret, "Failed to attach to DSI host\n");
	}

	/* Timestamp the diagnostic BTA window separately from the modeset. */
	{
		u8 pwr = 0, pixfmt = 0, dbv[2] = {}, id[3] = {};
		ssize_t lp, lf, lb, li;

		mutex_lock(&ctx->lock);
		dev_info(dev, "thyme-v9: diagnostic reads begin\n");
		lp = mipi_dsi_dcs_read(dsi, MIPI_DCS_GET_POWER_MODE, &pwr, 1);
		lf = mipi_dsi_dcs_read(dsi, MIPI_DCS_GET_PIXEL_FORMAT, &pixfmt, 1);
		lb = mipi_dsi_dcs_read(dsi, MIPI_DCS_GET_DISPLAY_BRIGHTNESS, dbv, 2);
		dev_info(dev, "thyme-v9: power/format/brightness read, ID reads begin\n");
		li = mipi_dsi_dcs_read(dsi, 0xda, &id[0], 1);
		li += mipi_dsi_dcs_read(dsi, 0xdb, &id[1], 1);
		li += mipi_dsi_dcs_read(dsi, 0xdc, &id[2], 1);
		dev_info(dev, "thyme-wake probe-sample: power_len=%zd power=%02x pixfmt_len=%zd pixfmt=%02x dbv_len=%zd dbv=%02x%02x id=%02x%02x%02x\n",
			 lp, pwr, lf, pixfmt, lb, dbv[0], dbv[1],
			 id[0], id[1], id[2]);
		/* Match the measured sleeping state, not a zero-length BTA response. */
		if (ctx->prepared && lp == 1 && pwr == 0x0c) {
			ret = thyme_init_sleeping_panel(dsi);
			if (!ret)
				ret = mipi_dsi_dcs_set_display_brightness_large(dsi, ctx->brightness);
			dev_info(dev, "thyme-late: firmware init + brightness rc=%d\n", ret);
			thyme_sample_te(dev);
		} else {
			dev_info(dev, "thyme-late: preserve prepared=%d len=%zd power=%02x\n",
				 ctx->prepared, lp, pwr);
		}
		mutex_unlock(&ctx->lock);
	}

	return 0;
}

static void j2s_mp_42_02_0a_dsc_remove(struct mipi_dsi_device *dsi)
{
	struct j2s_mp_42_02_0a_dsc *ctx = mipi_dsi_get_drvdata(dsi);
	int ret;

	ret = mipi_dsi_detach(dsi);
	if (ret < 0)
		dev_err(&dsi->dev, "Failed to detach from DSI host: %d\n", ret);

	drm_panel_remove(&ctx->panel);
}

static const struct of_device_id j2s_mp_42_02_0a_dsc_of_match[] = {
	{ .compatible = "mdss,j2s-mp-42-02-0a-dsc" }, // FIXME
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, j2s_mp_42_02_0a_dsc_of_match);

/* Diagnostic only. Read once on demand, never from the modeset path. */
static ssize_t panel_status_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	struct j2s_mp_42_02_0a_dsc *ctx = dev_get_drvdata(dev);
	u8 power = 0, dbv[2] = {};
	ssize_t p, b = -ENODATA;

	mutex_lock(&ctx->lock);
	if (!ctx->prepared) {
		mutex_unlock(&ctx->lock);
		return -EHOSTDOWN;
	}
	p = mipi_dsi_dcs_read(ctx->dsi, MIPI_DCS_GET_POWER_MODE, &power, 1);
	if (p == 1)
		b = mipi_dsi_dcs_read(ctx->dsi, MIPI_DCS_GET_DISPLAY_BRIGHTNESS,
				      dbv, sizeof(dbv));
	mutex_unlock(&ctx->lock);
	return sysfs_emit(buf, "power_len=%zd power=%02x dbv_len=%zd dbv=%02x%02x\n",
			  p, power, b, dbv[0], dbv[1]);
}
static DEVICE_ATTR_RO(panel_status);
static struct attribute *panel_diag_attrs[] = { &dev_attr_panel_status.attr, NULL };
ATTRIBUTE_GROUPS(panel_diag);

static struct mipi_dsi_driver j2s_mp_42_02_0a_dsc_driver = {
	.probe = j2s_mp_42_02_0a_dsc_probe,
	.remove = j2s_mp_42_02_0a_dsc_remove,
	.driver = {
		.name = "panel-j2s-mp-42-02-0a-dsc",
		.dev_groups = panel_diag_groups,
		.of_match_table = j2s_mp_42_02_0a_dsc_of_match,
	},
};
module_mipi_dsi_driver(j2s_mp_42_02_0a_dsc_driver);

MODULE_AUTHOR("linux-mdss-dsi-panel-driver-generator <fix@me>"); // FIXME
MODULE_DESCRIPTION("DRM driver for xiaomi 42 02 0a cmd mode dsc dsi panel");
MODULE_LICENSE("GPL");
