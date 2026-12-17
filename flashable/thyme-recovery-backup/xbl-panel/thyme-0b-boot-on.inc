/* XBL bootloader "J2 MP 42_02_0B POST" DSIInitSequence, verbatim.
 * Source: xbl.img @0x3516ca (see flashable/thyme-recovery-backup/xbl-panel/).
 * This is the only init sequence with on-device proof of lighting this panel.
 * dtypes preserved exactly (0x39 long / 0x05 short-no-param), no chaining.
 */
	{
		static const struct j2s_cmd boot_init[] = {
			{ MIPI_DSI_DCS_LONG_WRITE, 5, { 0x3b, 0x00, 0x18, 0x00, 0x18 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0x03, 0x01 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0x90, 0x01 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 19, { 0x91, 0x89, 0x28, 0x00, 0x0c, 0xc2, 0x00, 0x03, 0x1c, 0x01, 0x7e, 0x00, 0x0f, 0x08, 0xbb, 0x04, 0x3d, 0x10, 0xf0 } },
			{ MIPI_DSI_DCS_SHORT_WRITE, 1, { 0x2c } },
			{ MIPI_DSI_DCS_LONG_WRITE, 6, { 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x00 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 4, { 0xc0, 0x66, 0xf3, 0xc1 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0x6f, 0x06 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 4, { 0xb5, 0x2b, 0x0a, 0x32 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0x6f, 0x0b } },
			{ MIPI_DSI_DCS_LONG_WRITE, 4, { 0xb5, 0x33, 0x23, 0x2b } },
			{ MIPI_DSI_DCS_LONG_WRITE, 6, { 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0x6f, 0x01 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 4, { 0xd2, 0x00, 0x22, 0x33 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 6, { 0xce, 0x00, 0x00, 0x01, 0x00, 0x04 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 8, { 0xc3, 0x95, 0x01, 0x92, 0xd0, 0x22, 0x02, 0x00 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0x53, 0x20 } },
			{ MIPI_DSI_DCS_SHORT_WRITE, 1, { 0x35 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 5, { 0x2a, 0x00, 0x00, 0x04, 0x37 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 5, { 0x2b, 0x00, 0x00, 0x09, 0x23 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 5, { 0xff, 0xaa, 0x55, 0xa5, 0x81 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0x6f, 0x0f } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0xfd, 0x01 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0x6f, 0x10 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0xfd, 0x41 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 2, { 0x2f, 0x01 } },
		};
		static const struct j2s_cmd boot_sleep_out[] = {
			{ MIPI_DSI_DCS_SHORT_WRITE, 1, { 0x11 } },
		};
		static const struct j2s_cmd boot_disp_on[] = {
			{ MIPI_DSI_DCS_SHORT_WRITE, 1, { 0x29 } },
		};

		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, boot_init, ARRAY_SIZE(boot_init));
		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, boot_sleep_out, 1);
		mipi_dsi_msleep(&dsi_ctx, 120); /* FF 78 */
		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, boot_disp_on, 1);
		mipi_dsi_msleep(&dsi_ctx, 20); /* FF 14 */
	}

	if (!dsi_ctx.accum_err)
		thyme_observe(ctx, "after-display-on");
