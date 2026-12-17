/* Generated from vendor overlay-5.dtbo 0A timing@0 on-command table.
 * Records the vendor marks last_command=0 are chained into one
 * command-DMA burst (MIPI_DSI_MSG_CHAIN), matching dsi_ctrl.c.
 */

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x07);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc0, 0x10);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x03);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd4, 0x00);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x00);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x6f, 0x01);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb5, 0x00);

	{
		static const struct j2s_cmd grp[] = {
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0x6f, 0x01 } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0xc0, 0x33 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 5, { 0xb2, 0x58, 0x00, 0x08, 0x08 } },
		};

		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, grp, ARRAY_SIZE(grp));
	}

	{
		static const struct j2s_cmd grp[] = {
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0x6f, 0x01 } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0xca, 0x30 } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0xb5, 0x80 } },
		};

		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, grp, ARRAY_SIZE(grp));
	}

	{
		static const struct j2s_cmd grp[] = {
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0x6f, 0x01 } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0xc6, 0x13 } },
		};

		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, grp, ARRAY_SIZE(grp));
	}

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);

	{
		static const struct j2s_cmd grp[] = {
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0x6f, 0x01 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 7, { 0xd2, 0x00, 0x12, 0x61, 0x25, 0x43, 0x07 } },
		};

		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, grp, ARRAY_SIZE(grp));
	}

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb7, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb8, 0x48, 0x48, 0x48, 0x48);

	{
		static const struct j2s_cmd grp[] = {
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0x6f, 0x01 } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0xb3, 0x13 } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0x6f, 0x01 } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0xb4, 0x13 } },
		};

		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, grp, ARRAY_SIZE(grp));
	}

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcd, 0x05, 0x61);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x05);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb3, 0x88, 0x80);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb5, 0x04, 0x01);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb7, 0x04, 0x00, 0x00, 0x01);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb8, 0x04, 0x00, 0x00, 0x01);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);

	{
		static const struct j2s_cmd grp[] = {
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0x6f, 0x0d } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0xf3, 0xab } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0x6f, 0x05 } },
			{ MIPI_DSI_DCS_LONG_WRITE, 3, { 0xfd, 0x00, 0xda } },
		};

		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, grp, ARRAY_SIZE(grp));
	}

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);

	{
		static const struct j2s_cmd grp[] = {
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0x6f, 0x0a } },
			{ MIPI_DSI_DCS_SHORT_WRITE_PARAM, 2, { 0xfc, 0x02 } },
		};

		if (!dsi_ctx.accum_err)
			dsi_ctx.accum_err =
				j2s_send_group(ctx, grp, ARRAY_SIZE(grp));
	}

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x6f, 0x36);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf6, 0x42);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x00, 0x00);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x3b, 0x00, 0x0c, 0x00, 0x04);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x90, 0x01);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x93, 0xab, 0x28, 0x00, 0x0c, 0x02, 0x00, 0x02, 0x0e, 0x01, 0x1f, 0x00, 0x07, 0x08, 0xbb, 0x08, 0x7a, 0x10, 0xf0);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x03, 0x11);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x2c, 0x00);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x35, 0x00);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x53, 0x20);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x51, 0x00, 0x00, 0x00, 0x00);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x2a, 0x00, 0x00, 0x04, 0x37);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x2b, 0x00, 0x00, 0x09, 0x23);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x00);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb4, 0xcb, 0xbb, 0xbb, 0xaa, 0x99, 0x77, 0x66, 0x00, 0x00, 0x00, 0xb4, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0x86, 0x86, 0x3c, 0x3c, 0xf2, 0xf2, 0xa8, 0xa8, 0x36, 0x36, 0x36, 0x36, 0x0a);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x2f, 0x01);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x26, 0x01);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x11, 0x00);
	mipi_dsi_msleep(&dsi_ctx, 100);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x29, 0x00);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x00);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb5, 0x84);
