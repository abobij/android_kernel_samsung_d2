/*
 * Panel configuration for Samsung AMS391PJ01 ("Wendy") 480x800 DSI Command Mode
 * on Nokia Lumia 820 (arrow, MSM8960).
 */

#include "msm_fb.h"
#include "mipi_dsi.h"
#include "mipi_ams391pj01.h"

static struct msm_panel_info pinfo;

/* MSM8960 28nm DSI PHY settings (~384 MHz bitclk, 2 lanes, RGB888) */
static struct mipi_dsi_phy_ctrl wendy_dsi_phy_db = {
	/* regulator */
	{0x03, 0x0a, 0x04, 0x00, 0x20},
	/* timing */
	{0xab, 0x8a, 0x18, 0x00, 0x92, 0x97, 0x1b, 0x8c,
	 0x0c, 0x03, 0x04, 0xa0},
	/* phy ctrl */
	{0x5f, 0x00, 0x00, 0x10},
	/* strength */
	{0xff, 0x00, 0x06, 0x00},
	/* pll control */
	{0x00, 0x7f, 0x31, 0xda, 0x00, 0x50, 0x48, 0x63,
	 0x41, 0x0f, 0x01,
	 0x00, 0x14, 0x03, 0x00, 0x02, 0x00, 0x20, 0x00, 0x01, 0x00},
};

static int __init mipi_cmd_ams391pj01_wvga_pt_init(void)
{
	int ret;

	if (msm_fb_detect_client("mipi_cmd_ams391pj01"))
		return 0;

	pinfo.xres = 480;
	pinfo.yres = 800;
	pinfo.type = MIPI_CMD_PANEL;
	pinfo.pdest = DISPLAY_1;
	pinfo.wait_cycle = 0;
	pinfo.bpp = 24;

	pinfo.lcdc.h_back_porch = 16;
	pinfo.lcdc.h_front_porch = 23;
	pinfo.lcdc.h_pulse_width = 8;
	pinfo.lcdc.v_back_porch = 2;
	pinfo.lcdc.v_front_porch = 7;
	pinfo.lcdc.v_pulse_width = 2;
	pinfo.lcdc.border_clr = 0;
	pinfo.lcdc.underflow_clr = 0xff;
	pinfo.lcdc.hsync_skew = 0;

	pinfo.bl_max = 255;
	pinfo.bl_min = 1;
	pinfo.fb_num = 2;
	pinfo.clk_rate = 384000000;
	pinfo.clk_min = 384000000;
	pinfo.clk_max = 384000000;

	pinfo.lcd.vsync_enable = FALSE;
	pinfo.lcd.hw_vsync_mode = FALSE;
	pinfo.lcd.refx100 = 6000;
	pinfo.lcd.v_back_porch = 2;
	pinfo.lcd.v_front_porch = 7;
	pinfo.lcd.v_pulse_width = 2;

	pinfo.mipi.mode = DSI_CMD_MODE;
	pinfo.mipi.dst_format = DSI_CMD_DST_FORMAT_RGB888;
	pinfo.mipi.vc = 0;
	pinfo.mipi.rgb_swap = DSI_RGB_SWAP_RGB;
	pinfo.mipi.data_lane0 = TRUE;
	pinfo.mipi.data_lane1 = TRUE;
	pinfo.mipi.data_lane2 = FALSE;
	pinfo.mipi.data_lane3 = FALSE;
	pinfo.mipi.esc_byte_ratio = 4;
	pinfo.mipi.t_clk_post = 0x20;
	pinfo.mipi.t_clk_pre = 0x2d;
	pinfo.mipi.stream = 0;
	pinfo.mipi.mdp_trigger = DSI_CMD_TRIGGER_NONE;
	pinfo.mipi.dma_trigger = DSI_CMD_TRIGGER_SW;
	pinfo.mipi.te_sel = 0;
	pinfo.mipi.interleave_max = 1;
	pinfo.mipi.insert_dcs_cmd = TRUE;
	pinfo.mipi.wr_mem_continue = 0x3c;
	pinfo.mipi.wr_mem_start = 0x2c;
	pinfo.mipi.dsi_phy_db = &wendy_dsi_phy_db;
	pinfo.mipi.tx_eot_append = 0x01;
	pinfo.mipi.rx_eot_ignore = 0x0;
	pinfo.mipi.dlane_swap = 0x0;

	ret = mipi_ams391pj01_device_register(&pinfo, MIPI_DSI_PRIM,
					      MIPI_DSI_PANEL_WVGA_PT);
	if (ret)
		pr_err("%s: failed to register device (%d)\n", __func__, ret);

	return ret;
}

module_init(mipi_cmd_ams391pj01_wvga_pt_init);
