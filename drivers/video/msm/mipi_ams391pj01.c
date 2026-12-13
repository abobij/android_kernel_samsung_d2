/*
 * Samsung AMS391PJ01 ("Wendy") 480x800 24bpp AMOLED MIPI DSI Command Mode driver
 * for Nokia Lumia 820 (arrow, MSM8960).
 */

#include "msm_fb.h"
#include "mipi_dsi.h"
#include "mipi_ams391pj01.h"

static char wendy_exit_sleep[2]  = {0x11, 0x00};
static char wendy_colmod[2]      = {0x3A, 0x77}; /* 24bpp RGB888 */
static char wendy_caset[5]       = {0x2A, 0x00, 0x00, 0x01, 0xDF}; /* 0..479 */
static char wendy_paset[5]       = {0x2B, 0x00, 0x00, 0x03, 0x1F}; /* 0..799 */
static char wendy_madctl[2]      = {0x36, 0xD4};
static char wendy_wrctrld[2]     = {0x53, 0x2C};
static char wendy_wrdisbv[2]     = {0x51, 0xCC}; /* default ~80% brightness */
static char wendy_display_on[2]  = {0x29, 0x00};

static char wendy_display_off[2] = {0x28, 0x00};
static char wendy_enter_sleep[2] = {0x10, 0x00};

static struct dsi_cmd_desc wendy_cmd_on_cmds[] = {
	{DTYPE_DCS_WRITE,  1, 0, 0, 120, sizeof(wendy_exit_sleep), wendy_exit_sleep},
	{DTYPE_DCS_WRITE1, 1, 0, 0,   0, sizeof(wendy_colmod),     wendy_colmod},
	{DTYPE_DCS_LWRITE, 1, 0, 0,   0, sizeof(wendy_caset),      wendy_caset},
	{DTYPE_DCS_LWRITE, 1, 0, 0,   0, sizeof(wendy_paset),      wendy_paset},
	{DTYPE_DCS_WRITE1, 1, 0, 0,   0, sizeof(wendy_madctl),     wendy_madctl},
	{DTYPE_DCS_WRITE1, 1, 0, 0,   0, sizeof(wendy_wrctrld),    wendy_wrctrld},
	{DTYPE_DCS_WRITE1, 1, 0, 0,   5, sizeof(wendy_wrdisbv),    wendy_wrdisbv},
	{DTYPE_DCS_WRITE,  1, 0, 0,  10, sizeof(wendy_display_on), wendy_display_on},
};

static struct dsi_cmd_desc wendy_cmd_off_cmds[] = {
	{DTYPE_DCS_WRITE,  1, 0, 0,   0, sizeof(wendy_display_off), wendy_display_off},
	{DTYPE_DCS_WRITE,  1, 0, 0, 120, sizeof(wendy_enter_sleep), wendy_enter_sleep},
};

static char wendy_bl_cmd_buf[2] = {0x51, 0x00};
static struct dsi_cmd_desc wendy_backlight_cmd = {
	DTYPE_DCS_WRITE1, 1, 0, 0, 1, sizeof(wendy_bl_cmd_buf), wendy_bl_cmd_buf
};

static int mipi_ams391pj01_lcd_on(struct platform_device *pdev)
{
	struct msm_fb_data_type *mfd;
	struct dcs_cmd_req cmdreq;

	mfd = platform_get_drvdata(pdev);
	if (!mfd)
		return -ENODEV;
	if (mfd->key != MFD_KEY)
		return -EINVAL;

	pr_info("%s: sending Wendy DCS init sequence\n", __func__);

	cmdreq.cmds = wendy_cmd_on_cmds;
	cmdreq.cmds_cnt = ARRAY_SIZE(wendy_cmd_on_cmds);
	cmdreq.flags = CMD_REQ_COMMIT;
	cmdreq.rlen = 0;
	cmdreq.cb = NULL;
	mipi_dsi_cmdlist_put(&cmdreq);

	return 0;
}

static int mipi_ams391pj01_lcd_off(struct platform_device *pdev)
{
	struct msm_fb_data_type *mfd;
	struct dcs_cmd_req cmdreq;

	mfd = platform_get_drvdata(pdev);
	if (!mfd)
		return -ENODEV;
	if (mfd->key != MFD_KEY)
		return -EINVAL;

	cmdreq.cmds = wendy_cmd_off_cmds;
	cmdreq.cmds_cnt = ARRAY_SIZE(wendy_cmd_off_cmds);
	cmdreq.flags = CMD_REQ_COMMIT;
	cmdreq.rlen = 0;
	cmdreq.cb = NULL;
	mipi_dsi_cmdlist_put(&cmdreq);

	return 0;
}

static void mipi_ams391pj01_set_backlight(struct msm_fb_data_type *mfd)
{
	struct dcs_cmd_req cmdreq;

	wendy_bl_cmd_buf[1] = (unsigned char)mfd->bl_level;
	cmdreq.cmds = &wendy_backlight_cmd;
	cmdreq.cmds_cnt = 1;
	cmdreq.flags = CMD_REQ_COMMIT | CMD_CLK_CTRL;
	cmdreq.rlen = 0;
	cmdreq.cb = NULL;
	mipi_dsi_cmdlist_put(&cmdreq);
}

static int __devinit mipi_ams391pj01_lcd_probe(struct platform_device *pdev)
{
	if (pdev->id == 0)
		return 0;

	msm_fb_add_device(pdev);
	return 0;
}

static struct platform_driver this_driver = {
	.probe = mipi_ams391pj01_lcd_probe,
	.driver = {
		.name = "mipi_ams391pj01",
	},
};

static struct msm_fb_panel_data ams391pj01_panel_data = {
	.on = mipi_ams391pj01_lcd_on,
	.off = mipi_ams391pj01_lcd_off,
	.set_backlight = mipi_ams391pj01_set_backlight,
};

static int ch_used[3];

int mipi_ams391pj01_device_register(struct msm_panel_info *pinfo,
				    u32 channel, u32 panel)
{
	struct platform_device *pdev = NULL;
	int ret;

	if ((channel >= 3) || ch_used[channel])
		return -ENODEV;

	ch_used[channel] = TRUE;

	ret = platform_driver_register(&this_driver);
	if (ret) {
		pr_err("%s: platform_driver_register failed (%d)\n",
		       __func__, ret);
		return ret;
	}

	pdev = platform_device_alloc("mipi_ams391pj01", (panel << 8) | channel);
	if (!pdev)
		return -ENOMEM;

	ams391pj01_panel_data.panel_info = *pinfo;
	ret = platform_device_add_data(pdev, &ams391pj01_panel_data,
				       sizeof(ams391pj01_panel_data));
	if (ret) {
		pr_err("%s: platform_device_add_data failed (%d)\n",
		       __func__, ret);
		goto err_device_put;
	}

	ret = platform_device_add(pdev);
	if (ret) {
		pr_err("%s: platform_device_add failed (%d)\n",
		       __func__, ret);
		goto err_device_put;
	}

	return 0;

err_device_put:
	platform_device_put(pdev);
	return ret;
}
