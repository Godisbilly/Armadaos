// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 FIXME
// Generated with linux-mdss-dsi-panel-driver-generator from vendor device tree:
//   Copyright (c) 2013, The Linux Foundation. All rights reserved. (FIXME)

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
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

static int j2s_mp_42_02_0a_dsc_on(struct j2s_mp_42_02_0a_dsc *ctx)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

#include "thyme-0a-60hz-on.inc"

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

static int j2s_mp_42_02_0a_dsc_prepare(struct drm_panel *panel)
{
	struct j2s_mp_42_02_0a_dsc *ctx = to_j2s_mp_42_02_0a_dsc(panel);
	struct device *dev = &ctx->dsi->dev;
	struct drm_dsc_picture_parameter_set pps;
	int ret;

	mutex_lock(&ctx->lock);
	if (ctx->prepared) {
		ret = 0;
		goto unlock;
	}

	ret = regulator_bulk_enable(ARRAY_SIZE(j2s_mp_42_02_0a_dsc_supplies), ctx->supplies);
	if (ret < 0) {
		dev_err(dev, "Failed to enable regulators: %d\n", ret);
		goto unlock;
	}

	j2s_mp_42_02_0a_dsc_reset(ctx);

	ret = j2s_mp_42_02_0a_dsc_on(ctx);
	if (ret < 0) {
		dev_err(dev, "Failed to initialize panel: %d\n", ret);
		goto power_off;
	}

	drm_dsc_pps_payload_pack(&pps, &ctx->dsc);

	ret = mipi_dsi_picture_parameter_set(ctx->dsi, &pps);
	if (ret < 0) {
		dev_err(panel->dev, "failed to transmit PPS: %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_compression_mode(ctx->dsi, true);
	if (ret < 0) {
		dev_err(dev, "failed to enable compression mode: %d\n", ret);
		goto power_off;
	}

	msleep(28); /* TODO: Is this panel-dependent? */
	ctx->prepared = true;
	ret = 0;
	goto unlock;

power_off:
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	regulator_bulk_disable(ARRAY_SIZE(j2s_mp_42_02_0a_dsc_supplies), ctx->supplies);
unlock:
	mutex_unlock(&ctx->lock);
	return ret;
}

static int j2s_mp_42_02_0a_dsc_unprepare(struct drm_panel *panel)
{
	struct j2s_mp_42_02_0a_dsc *ctx = to_j2s_mp_42_02_0a_dsc(panel);
	struct device *dev = &ctx->dsi->dev;
	int ret;

	mutex_lock(&ctx->lock);
	if (!ctx->prepared)
		goto unlock;

	ctx->prepared = false;
	ret = j2s_mp_42_02_0a_dsc_off(ctx);
	if (ret < 0)
		dev_err(dev, "Failed to un-initialize panel: %d\n", ret);

	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	regulator_bulk_disable(ARRAY_SIZE(j2s_mp_42_02_0a_dsc_supplies), ctx->supplies);
	ctx->brightness = 0;

unlock:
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
	struct mipi_dsi_multi_context seq = { .dsi = ctx->dsi };
	u16 brightness = backlight_get_brightness(bl);
	int ret = 0;

	mutex_lock(&ctx->lock);
	/* DRM replays the requested brightness when the panel is enabled. */
	if (!ctx->prepared)
		goto unlock;

	/* Normal (non-AOD) 0A backlight path: stock low/high VI table before 0x51. */
	mipi_dsi_dcs_write_seq_multi(&seq, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	if (brightness >= 246)
		mipi_dsi_dcs_write_seq_multi(&seq, 0xb9, 0x1f, 0x1f, 0x1f, 0x1f,
					     0x1f, 0x1f, 0x1f, 0x1f);
	else
		mipi_dsi_dcs_write_seq_multi(&seq, 0xb9, 0x1a, 0x1a, 0x1a, 0x1a,
					     0x1a, 0x1a, 0x1a, 0x1a);
	if (seq.accum_err) {
		ret = seq.accum_err;
		goto unlock;
	}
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

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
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

	/* Stock J2S MP 42 02 0A: two 540-pixel DSC slices per packet. */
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
