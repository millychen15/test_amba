--[[
History:
  2019-10-10 - [Teng Huang] created file

Copyright (c) 2019 Ambarella International LP

This file and its contents ("Software") are protected by intellectual
property rights including, without limitation, U.S. and/or foreign
copyrights. This Software is also the confidential and proprietary
information of Ambarella International LP and its licensors. You may not use, reproduce,
disclose, distribute, modify, or otherwise prepare derivative works of this
Software or any portion thereof except pursuant to a signed license agreement
or nondisclosure agreement with Ambarella International LP or its authorized affiliates.
In the absence of such an agreement, you agree to promptly notify and return
this Software to Ambarella International LP

THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF NON-INFRINGEMENT,
MERCHANTABILITY, AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL AMBARELLA INTERNATIONAL LP OR ITS AFFILIATES BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; COMPUTER FAILURE OR MALFUNCTION; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.

--]]


global = {
	version = 0xffff, --the version of config file(hex format)
	mod = 0x20230512, --the modified date(hex format)
	amage_server_enable = 1, --1:enable Amage server; 0:disable Amage server
	preload_enable = 0, --0:disable preload and save; 1:enable preload and save
	ir_proc_enable = 0, --0:disable the ir proc; 1:enable the ir proc
	statis_zero_copy_enable = 0, --0:iav copy img stats to user 1:iav report img stats offset
}

channel_0 ={
	load_adj_data_mode = 0, --0:load default binary; 1:load customer adj binary below
	adj_param_binary_file_name = "/usr/share/ambarella/idsp/adj_param.bin",

	load_aeb_data_mode = 0, --0:load default binary; 1:load customer aeb binary below
	aeb_param_binary_file_name = "/usr/share/ambarella/idsp/aeb_param.bin",

	load_cc_3d_data_mode = 0, --0:load default binary; 1:load customer cc_3d binary below
	cc_3d_01_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_01_param.bin",
	cc_3d_02_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_02_param.bin",
	cc_3d_03_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_03_param.bin",
	cc_3d_04_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_04_param.bin",

	load_awb_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	awb_calibration_low_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/low_ct_awb.bin",
	awb_calibration_high_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/high_ct_awb.bin",

	load_sbp_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	sbp_calibration_binary_file_name = "/usr/share/ambarella/idsp/calibration/bad_pixel.bin",
	load_vignette_calibration_load_mode = 0, --0: don't load; 1:load low CCT and high CCT binary in default path; 
												--2:load customer low CCT and high CCT binary below
	vignette_calibration_low_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/low_ct_lens_shading.bin",
	vignette_calibration_high_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/high_ct_lens_shading.bin",
	load_ca_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	ca_calibration_binary_file_name = "/usr/share/ambarella/idsp/calibration/ca.bin",
	ca_calibration_compensation_ratio = 0, --0~1024, unit is 1024

	load_aisp_nn_load_mode = 0, --0:load default binary; 1:load customer aisp nn binary below
	aisp_nn_binary_file_name = "/usr/share/ambarella/idsp/aisp/imx274_rgb_2xhdr_1920x1080_aisp_nn.bin",
	load_aisp_key_load_mode = 0, --0:load default binary; 1:load customer aisp key binary below
	aisp_key_binary_file_name = "/usr/share/ambarella/idsp/aisp/dev_encrypt_pek.bin",
	load_aisp_digest_load_mode = 0, --0:load default binary; 1:load customer aisp digest binary below
	aisp_digest_binary_file_name = "/usr/share/ambarella/idsp/aisp/dev_encrypt_pek.digest",
	load_aisp_cert_load_mode = 0, --0:load default binary; 1:load customer aisp CERT binary below
	aisp_cert_binary_file_name = "/usr/share/ambarella/idsp/aisp/license_cert.bin",
	load_aisp_config_mode = 0; --0:load default binary; 1: load customer aisp cert binary bwlow
	aisp_config_file_name = "/usr/share/ambarella/idsp/aisp/aisp_config.lua",

	ir_proc_day_night_switch_enable = 0, --0:don't run the day and night switch; 1:run the day and night switch
	ir_proc_shield_warning_enable = 0, --0:don't run the shield warning; 1:run the shield warning
	ir_led_ctrl_enable = 0, --0:don't control the ir led; 1:control the ir led
	ir_proc_als_mode = 0, --0:rgbir sensor; 1:rgb sensor
	ir_proc_rgbir_config = {
		rgbir_day_to_night_threshold = 9500,
		rgbir_night_to_day_threshold = 19000,
		rgbir_day_to_night_sensitivity = 30,
		rgbir_night_to_day_sensitivity = 25,
	},
	ir_proc_rgb_config = {
		rgb_vis_ratio = 512,
		rgb_ir_mul_ratio = 1024,
		rgb_day_to_night_threshold_r = 280,
		rgb_day_to_night_threshold_b = 250,
		rgb_night_to_day_threshold_r = 450,
		rgb_night_to_day_threshold_b = 450,
		rgb_day_to_night_sensitivity = 30,
		rgb_night_to_day_sensitivity = 25,
		rgb_normalize_unit_r = 200,
		rgb_normalize_unit_b = 490,
	},
	light_intensity_base = 4000,
	light_intensity_strength = 50,

	use_amba_default_aaa_config = 0, --0:use 3A config in this lua; 1:bypass this lua and use default 3A config
	debug_log_level = 0, --ae=0x1, awb=0x2, af=0x4, parser=0x8, main=0x10, hdr=0x20, debug=0x40, group_aaa=0x80
	slow_shutter_ctrl = 0, --0: disable slow shutter; 1: enable slow shutter

	image_adjustment_config = {
		adj_enable = 1, --0: disable ADJ; 1:enable ADJ
		rgb2yuv_style = "tv", --options: "tv", "pc", "custom"
		img_property = {
			brightness = 0, --unit=1, range:-255-+255
			saturation = 64, --unit=64, range:0-255
			hue = 0, --unit=1, range:-15-+15
			contrast_config = {
				mode = 0,--0:curve based; 1:auto
				strength = 64, --unit=64, range:0-128, 128 means the greatest contrast
			},
		},
		sharpen_property = {
			cfa_noise_level_ratio = 64, --unit=8, range:24-192, lower value mean sharper effect
			cfa_extent_regular_ratio = 64, --unit=64
			both_max_change_ratio = 16, --unit=2, range:0-48, higher value mean sharper effect
			sharpen_CoringidxScale_ratio = 64, --unit=32, higher value mean sharper effect
			sharpen_fractionalBits = 3, --unit=1, range:1-3, lower value mean sharper effect
			asf_alpha_max_ratio = 64, --unit=64
			asf_level_str_adj_str_ratio = 64, --unit=64
			asf_directional_decide_ratio = 64, --unit=64
			final_sharpen_fir_specify_ratio = 64, --unit=64
			final_sharpen_fir_str_dir_ratio = 64, --unit=64
			final_sharpen_fir_str_iso_ratio = 64, --unit=64
			final_sharpen_sacle_coring_ratio = 64, --unit=64
		},
		mctf_property = {
			mctf_alpha_ratio = 64, --unit=8, range:24-256, lower value mean more dramatic effect
			mctf_threshold_ratio = 64, --unit=16, range:0-256, higher value mean more dramatic effect
			mctf_adv_iso_noise_level_ratio = 64, --unit=16, range:0-256, higher value mean more dramatic effect
			mctf_temporal_max_change_ratio = 64, --unit=16, range:0-256, higher value mean more dramatic effect
			motion_detect_noise_base_ratio = 64, --unit=16, range:0-256, higher value mean more dramatic effect
		},
		contrast_enhancement_input_table_cntl = {
			mode = 1, --1:auto; 0:manual
			input_strength = 128, --unit 128, range:1-255
			input_table = {
				0,0,0,0,
			},
		},
		contrast_enhancement_output_table_cntl = {
			mode = 1, --1:auto; 0:manual
			output_strength = 128, --unit 128, range:1-255
			output_table = {
				0,0,0,
			},
		},
		contrast_enhancement_boost_table_cntl = {
			mode = 1, --1:auto; 0:manual
			boost_strength = {
				128,128,128,128,128,128,128,128,
			},
			boost_table = {
				0,0,
			},
		},
		gain_based_ce_boost_config = {
			mode = 0, --0:disable;1:enable
			boost_strength_table = {
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --6db
				128,128,128,128,128,128,128,128,   --12db
				128,128,128,128,128,128,128,128,   --18db
				128,128,128,128,128,128,128,128,   --24db
				128,128,128,128,128,128,128,128,   --30db
				128,128,128,128,128,128,128,128,   --36db
				128,128,128,128,128,128,128,128,   --42db
				128,128,128,128,128,128,128,128,   --48db
				128,128,128,128,128,128,128,128,   --54db
				128,128,128,128,128,128,128,128,   --60db
				128,128,128,128,128,128,128,128,   --66db
				128,128,128,128,128,128,128,128,   --72db
				128,128,128,128,128,128,128,128,   --78db
				128,128,128,128,128,128,128,128,   --84db
				128,128,128,128,128,128,128,128,   --90db
				128,128,128,128,128,128,128,128,   --96db
				128,128,128,128,128,128,128,128,   --102db
			},
		},
		defog_strength_cntl = {
			mode = 0, --1:enable; 0:disable
			defog_strength = {
				7,5,4,3,
			}, --range:0-128
		},
		contrast_enhancement_input_output_config ={
			--ce_gamma = 4096, --unit=4096, for linear is 4096, for buildin is 4096 and for 2xHDR is 4916
			--ce_offset = 50, --unit=1, for linear is 0, for buildin is 50 and for 2xHDR is 100
		},
		blackwhite_mode = 0, --0:disable, 1:enable
		sharpen_strength_level = 6, --default=6, range:0-11
		mctf_strength_level = 6, --default=6 , range:0-11
		whitebalance_ratio = {
			whitebalance_r_ratio = 128,
			whitebalance_b_ratio = 128,
		},
		group_aaa_config = {
			awb_mode = 0, --0:merge all statistics to one channel; 1:run AWB in each channel, use weight to switch
			compensation_mode = 0, --0:disable; 1:static compensation;
									--2:dynamic compensation. For a group in N channels([VIN0, VIN1, VIN2, VIN3]), optimize N-1 overlap areas([VIN0, VIN1], [VIN1, VIN2], [VIN2, VIN3]);
									--3:dynamic compensation. Optimize all overlap areas for circular stitching
			static_compensation_wb_r_gain = 1024, --unit=1024, static compenstaion R gain
			static_compensation_wb_g_gain = 1024, --unit=1024, static compenstaion G gain
			static_compensation_wb_b_gain = 1024, --unit=1024, static compenstaion B gain
		},
	},
	awb_config = {
		awb_enable = 1,
		awb_environment = "automatic", --options: "automatic", "indoor", "incandescent", "d4000", "d5000", "sunny", "cloudy", "flash", "fluorescent", "fluorescent_h", "underwater", "custom", "outdoor"
		awb_mode = "automatic", --options: "automatic", "incandescent", "d4000", "d5000", "sunny", "cloudy", "flash", fluorescent", "fluorescent_h", "underwater", "custom", "outdoor"
		awb_method = "normal", --options: "normal", "manual", "grey_world"
		awb_failure_remedy = "fail_do_nothing", --options: "fail_do_nothing", "const_gain",
		--awb_speed = 128, --unit=1, range:1-255, higher value mean higher AWB speed, default for linear is 128 while 160 for buildin and 2xHDR
		custom_gain = {
			r_gain = 0,
			g_gain = 0,
			b_gain = 0,
		},
		awb_calibration_infomation = {
			awb_calibration_thre_r = 500,
			awb_calibration_thre_b = 300,
			awb_calibration_shift_org_gain_0 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_org_gain_1 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_ref_gain_0 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_ref_gain_1 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
		},
	},
	ae_config = {
		ae_enable = 1, --0: disable AE; 1:enable AE
		--ae_speed_level = 5, --unit=1, range:0-8, 8 is the fastest, default values: 5 for linear, 8 for buildin and 2xHDR
		--ae_auto_knee = 128, --range:0-255, default values: 128 for linear and buildin, 64 for 2xHDR
		ae_target_ratio = 1024, --unit=1024, range:256-4096, 256 is 25%, 512 is 50%, 2048 is 200%
		ae_expo_ratio_first = 0, --0: old default expo method; 1: expo_ratio first; 2: long_shutter first
		ae_meter_config = {
			mode = 1, -- 0: spot, 1: center, 2: average, 3: customer, 4: group, load ae_metering_table
			meter_roi = { -- it will be loaded only when ae_metering_mode = 3 if channel's resolution is 4k or less than 4k, this table'size should be 12*8
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			},
			--[[
			meter_roi = { -- it will be loaded only when ae_metering_mode = 3; if channel's resolution is more than 4k, this table'size should be 24*16
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			},
			]]
		},

	},
}

channel_1 ={
	load_adj_data_mode = 0, --0:load default binary; 1:load customer aeb binary below
	adj_param_binary_file_name = "/usr/share/ambarella/idsp/adj_param.bin",

	load_aeb_data_mode = 0, --0:load default binary; 1:load customer aeb binary below
	aeb_param_binary_file_name = "/usr/share/ambarella/idsp/aeb_param.bin",

	load_cc_3d_data_mode = 0, --0:load default binary; 1:load customer cc_3d binary below
	cc_3d_01_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_01_param.bin",
	cc_3d_02_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_02_param.bin",
	cc_3d_03_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_03_param.bin",
	cc_3d_04_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_04_param.bin",

	load_awb_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	awb_calibration_low_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/low_ct_awb.bin",
	awb_calibration_high_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/high_ct_awb.bin",
	load_sbp_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	sbp_calibration_binary_file_name = "/usr/share/ambarella/idsp/calibration/bad_pixel.bin",
	load_vignette_calibration_load_mode = 0, --0: don't load; 1:load low CCT and high CCT binary in default path; 
												--2:load customer low CCT and high CCT binary below
	vignette_calibration_low_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/low_ct_lens_shading.bin",
	vignette_calibration_high_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/high_ct_lens_shading.bin",
	load_ca_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	ca_calibration_binary_file_name = "/usr/share/ambarella/idsp/calibration/ca.bin",
	ca_calibration_compensation_ratio = 0, --0~1024, unit is 1024

	ir_proc_day_night_switch_enable = 0, --0:don't run the day and night switch; 1:run the day and night switch
	ir_proc_shield_warning_enable = 0, --0:don't run the shield warning; 1:run the shield warning
	ir_led_ctrl_enable = 0, --0:don't control the ir led; 1:control the ir led
	ir_proc_als_mode = 0, --0:rgbir sensor; 1:rgb sensor
	ir_proc_rgbir_config = {
		rgbir_day_to_night_threshold = 9500,
		rgbir_night_to_day_threshold = 19000,
		rgbir_day_to_night_sensitivity = 30,
		rgbir_night_to_day_sensitivity = 25,
	},
	ir_proc_rgb_config = {
		rgb_vis_ratio = 512,
		rgb_ir_mul_ratio = 1024,
		rgb_day_to_night_threshold_r = 280,
		rgb_day_to_night_threshold_b = 250,
		rgb_night_to_day_threshold_r = 450,
		rgb_night_to_day_threshold_b = 450,
		rgb_day_to_night_sensitivity = 30,
		rgb_night_to_day_sensitivity = 25,
		rgb_normalize_unit_r = 200,
		rgb_normalize_unit_b = 490,
	},
	light_intensity_base = 4000,
	light_intensity_strength = 50,

	use_amba_default_aaa_config = 0, --0:use 3A config in this lua; 1:bypass this lua and use default 3A config
	debug_log_level = 0, --ae=0x1, awb=0x2, af=0x4, parser=0x8, main=0x10, hdr=0x20, debug=0x40, group_aaa=0x80
	slow_shutter_ctrl = 0, --0: disable slow shutter; 1: enable slow shutter

	image_adjustment_config = {
		adj_enable = 1, --0: disable ADJ; 1:enable ADJ
		rgb2yuv_style = "tv", --options: "tv", "pc", "custom"
		img_property = {
			brightness = 0, --unit=1, range:-255-+255
			saturation = 64, --unit=64, range:0-255
			hue = 0, --unit=1, range:-15-+15
			contrast_config = {
				mode = 0,--0:curve based; 1:auto
				strength = 64, --unit=64, range:0-128, 128 means the greatest contrast
			},
		},
		sharpen_property = {
			cfa_noise_level_ratio = 64, --unit=8, range:24-192, lower value mean sharper effect
			cfa_extent_regular_ratio = 64, --unit=64
			both_max_change_ratio = 16, --unit=2, range:0-48, higher value mean sharper effect
			sharpen_CoringidxScale_ratio = 64, --unit=32, higher value mean sharper effect
			sharpen_fractionalBits = 3, --unit=1, range:1-3, lower value mean sharper effect
			asf_alpha_max_ratio = 64, --unit=64
			asf_level_str_adj_str_ratio = 64, --unit=64
			asf_directional_decide_ratio = 64, --unit=64
			final_sharpen_fir_specify_ratio = 64, --unit=64
			final_sharpen_fir_str_dir_ratio = 64, --unit=64
			final_sharpen_fir_str_iso_ratio = 64, --unit=64
			final_sharpen_sacle_coring_ratio = 64, --unit=64
		},
		mctf_property = {
			mctf_alpha_ratio = 64, --unit=8, range:24-256, lower value mean more dramatic effect
			mctf_threshold_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
			mctf_adv_iso_noise_level_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
			mctf_temporal_max_change_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
			motion_detect_noise_base_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
		},
		contrast_enhancement_input_table_cntl = {
			mode = 1, --1:auto; 0:manual
			input_strength = 128, --unit 128 range:1-255
			input_table = {
				0,0,0,0,
			},
		},
		contrast_enhancement_output_table_cntl = {
			mode = 1, --1:auto; 0:manual
			output_strength = 128, --unit 128 range:1-255
			output_table = {
				0,0,0,
			},
		},
		contrast_enhancement_boost_table_cntl = {
			mode = 1, --1:auto; 0:manual
			boost_strength = {
				128,128,128,128,128,128,128,128,
			},
			boost_table = {
				0,0,
			},
		},
		gain_based_ce_boost_config = {
			mode = 0, --0:disable;1:enable
			boost_strength_table = {
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --6db
				128,128,128,128,128,128,128,128,   --12db
				128,128,128,128,128,128,128,128,   --18db
				128,128,128,128,128,128,128,128,   --24db
				128,128,128,128,128,128,128,128,   --30db
				128,128,128,128,128,128,128,128,   --36db
				128,128,128,128,128,128,128,128,   --42db
				128,128,128,128,128,128,128,128,   --48db
				128,128,128,128,128,128,128,128,   --54db
				128,128,128,128,128,128,128,128,   --60db
				128,128,128,128,128,128,128,128,   --66db
				128,128,128,128,128,128,128,128,   --72db
				128,128,128,128,128,128,128,128,   --78db
				128,128,128,128,128,128,128,128,   --84db
				128,128,128,128,128,128,128,128,   --90db
				128,128,128,128,128,128,128,128,   --96db
				128,128,128,128,128,128,128,128,   --102db
			},
		},
		defog_strength_cntl = {
			mode = 0, --1:enable; 0:disable
			defog_strength = {
				7,5,4,3,
			}, --range:0-128
		},
		contrast_enhancement_input_output_config ={
			--ce_gamma = 4096, --unit=4096, for linear is 4096, for buildin is 4096 and for 2xHDR is 4916
			--ce_offset = 50, --unit=1, for linear is 0, for buildin is 50 and for 2xHDR is 100
		},
		blackwhite_mode = 0, --0:disable, 1:enable
		sharpen_strength_level = 6, --default=6, range:0-11
		mctf_strength_level = 6, --default=6 , range:0-11
		whitebalance_ratio = {
			whitebalance_r_ratio = 128,
			whitebalance_b_ratio = 128,
		},
		group_aaa_config = {
			awb_mode = 0, --0:merge all statistics to one channel; 1:run AWB in each channel, use weight to switch
			compensation_mode = 0, --0:disable; 1:static compensation;
									--2:dynamic compensation. For a group in N channels([VIN0, VIN1, VIN2, VIN3]), optimize N-1 overlap areas([VIN0, VIN1], [VIN1, VIN2], [VIN2, VIN3]);
									--3:dynamic compensation. Optimize all overlap areas for circular stitching
			static_compensation_wb_r_gain = 1024, --unit=1024, static compenstaion R gain
			static_compensation_wb_g_gain = 1024, --unit=1024, static compenstaion G gain
			static_compensation_wb_b_gain = 1024, --unit=1024, static compenstaion B gain
		},
	},
	awb_config = {
		awb_enable = 1,
		awb_environment = "automatic", --options: "indoor", "incandescent", "d4000", "d5000", "sunny", "cloudy", "flash", "fluorescent", "fluorescent_h", "underwater", "custom", "outdoor", "automatic"
		awb_mode = "automatic", --options: "automatic", "incandescent", "d4000", "d5000", "sunny", "cloudy", "flash", fluorescent", "fluorescent_h", "underwater", "custom", "outdoor"
		awb_method = "normal", --options: "normal", "manual", "grey_world"
		awb_failure_remedy = "fail_do_nothing", --options: "fail_do_nothing", "const_gain",
		--awb_speed = 128, --unit=1, rang:1-255, higher value mean higher AWB speed, default for linear is 128 while 160 for buildin and 2xHDR
		custom_gain = {
			r_gain = 0,
			g_gain = 0,
			b_gain = 0,
		},
		awb_calibration_infomation = {
			awb_calibration_thre_r = 500,
			awb_calibration_thre_b = 300,
			awb_calibration_shift_org_gain_0 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_org_gain_1 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_ref_gain_0 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_ref_gain_1 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
		},
	},
	ae_config = {
		ae_enable = 1, --0: disable AE; 1:enable AE
		--ae_speed_level = 5, --unit=1, range:0-8, 8 is the fastest, default for linear is 5 while 8 for buildin and 2xHDR
		--ae_auto_knee = 128, --range:0-255, default for linear and buildin is 128 while 64 for 2xHDR
		ae_target_ratio = 1024, --unit=1024, range:256-4096, 256 is 25%, 512 is 50%, 2048 is 200%
		ae_expo_ratio_first = 0, --0: old default expo method; 1: expo_ratio first; 2: long_shutter first
		ae_meter_config = {
			mode = 1, -- 0: spot, 1: center, 2: average, 3: customer, 4: group, load ae_metering_table
			meter_roi = { -- it will be loaded only when ae_metering_mode = 3 if channel's resolution is 4k or less than 4k, this table'size should be 12*8
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			},
			--[[
			meter_roi = { -- it will be loaded only when ae_metering_mode = 3; if channel's resolution is more than 4k, this table'size should be 24*16
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			},
			]]
		},

	},
}

channel_2 ={
	load_adj_data_mode = 0, --0:load default binary; 1:load customer aeb binary below
	adj_param_binary_file_name = "/usr/share/ambarella/idsp/adj_param.bin",

	load_aeb_data_mode = 0, --0:load default binary; 1:load customer aeb binary below
	aeb_param_binary_file_name = "/usr/share/ambarella/idsp/aeb_param.bin",

	load_cc_3d_data_mode = 0, --0:load default binary; 1:load customer cc_3d binary below
	cc_3d_01_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_01_param.bin",
	cc_3d_02_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_02_param.bin",
	cc_3d_03_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_03_param.bin",
	cc_3d_04_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_04_param.bin",

	load_awb_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	awb_calibration_low_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/low_ct_awb.bin",
	awb_calibration_high_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/high_ct_awb.bin",
	load_sbp_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	sbp_calibration_binary_file_name = "/usr/share/ambarella/idsp/calibration/bad_pixel.bin",
	load_vignette_calibration_load_mode = 0, --0: don't load; 1:load low CCT and high CCT binary in default path; 
												--2:load customer low CCT and high CCT binary below
	vignette_calibration_low_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/low_ct_lens_shading.bin",
	vignette_calibration_high_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/high_ct_lens_shading.bin",
	load_ca_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	ca_calibration_binary_file_name = "/usr/share/ambarella/idsp/calibration/ca.bin",
	ca_calibration_compensation_ratio = 0, --0~1024, unit is 1024

	ir_proc_day_night_switch_enable = 0, --0:don't run the day and night switch; 1:run the day and night switch
	ir_proc_shield_warning_enable = 0, --0:don't run the shield warning; 1:run the shield warning
	ir_led_ctrl_enable = 0, --0:don't control the ir led; 1:control the ir led
	ir_proc_als_mode = 0, --0:rgbir sensor; 1:rgb sensor
	ir_proc_rgbir_config = {
		rgbir_day_to_night_threshold = 9500,
		rgbir_night_to_day_threshold = 19000,
		rgbir_day_to_night_sensitivity = 30,
		rgbir_night_to_day_sensitivity = 25,
	},
	ir_proc_rgb_config = {
		rgb_vis_ratio = 512,
		rgb_ir_mul_ratio = 1024,
		rgb_day_to_night_threshold_r = 280,
		rgb_day_to_night_threshold_b = 250,
		rgb_night_to_day_threshold_r = 450,
		rgb_night_to_day_threshold_b = 450,
		rgb_day_to_night_sensitivity = 30,
		rgb_night_to_day_sensitivity = 25,
		rgb_normalize_unit_r = 200,
		rgb_normalize_unit_b = 490,
	},
	light_intensity_base = 4000,
	light_intensity_strength = 50,

	use_amba_default_aaa_config = 0, --0:use 3A config in this lua; 1:bypass this lua and use default 3A config
	debug_log_level = 0, --ae=0x1, awb=0x2, af=0x4, parser=0x8, main=0x10, hdr=0x20, debug=0x40, group_aaa=0x80
	slow_shutter_ctrl = 0, --0: disable slow shutter; 1: enable slow shutter

	image_adjustment_config = {
		adj_enable = 1, --0: disable ADJ; 1:enable ADJ
		rgb2yuv_style = "tv", --options: "tv", "pc", "custom"
		img_property = {
			brightness = 0, --unit=1, range:-255-+255
			saturation = 64, --unit=64, range:0-255
			hue = 0, --unit=1, range:-15-+15
			contrast_config = {
				mode = 0,--0:curve based; 1:auto
				strength = 64, --unit=64, range:0-128, 128 means the greatest contrast
			},
		},
		sharpen_property = {
			cfa_noise_level_ratio = 64, --unit=8, range:24-192, lower value mean sharper effect
			cfa_extent_regular_ratio = 64, --unit=64
			both_max_change_ratio = 16, --unit=2, range:0-48, higher value mean sharper effect
			sharpen_CoringidxScale_ratio = 64, --unit=32, higher value mean sharper effect
			sharpen_fractionalBits = 3, --unit=1, range:1-3, lower value mean sharper effect
			asf_alpha_max_ratio = 64, --unit=64
			asf_level_str_adj_str_ratio = 64, --unit=64
			asf_directional_decide_ratio = 64, --unit=64
			final_sharpen_fir_specify_ratio = 64, --unit=64
			final_sharpen_fir_str_dir_ratio = 64, --unit=64
			final_sharpen_fir_str_iso_ratio = 64, --unit=64
			final_sharpen_sacle_coring_ratio = 64, --unit=64
		},
		mctf_property = {
			mctf_alpha_ratio = 64, --unit=8, range:24-256, lower value mean more dramatic effect
			mctf_threshold_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
			mctf_adv_iso_noise_level_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
			mctf_temporal_max_change_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
			motion_detect_noise_base_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
		},
		contrast_enhancement_input_table_cntl = {
			mode = 1, --1:auto; 0:manual
			input_strength = 128, --unit 128 range:1-255
			input_table = {
				0,0,0,0,
			},
		},
		contrast_enhancement_output_table_cntl = {
			mode = 1, --1:auto; 0:manual
			output_strength = 128, --unit 128 range:1-255
			output_table = {
				0,0,0,
			},
		},
		contrast_enhancement_boost_table_cntl = {
			mode = 1, --1:auto; 0:manual
			boost_strength = {
				128,128,128,128,128,128,128,128,
			},
			boost_table = {
				0,0,
			},
		},
		gain_based_ce_boost_config = {
			mode = 0, --0:disable;1:enable
			boost_strength_table = {
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --6db
				128,128,128,128,128,128,128,128,   --12db
				128,128,128,128,128,128,128,128,   --18db
				128,128,128,128,128,128,128,128,   --24db
				128,128,128,128,128,128,128,128,   --30db
				128,128,128,128,128,128,128,128,   --36db
				128,128,128,128,128,128,128,128,   --42db
				128,128,128,128,128,128,128,128,   --48db
				128,128,128,128,128,128,128,128,   --54db
				128,128,128,128,128,128,128,128,   --60db
				128,128,128,128,128,128,128,128,   --66db
				128,128,128,128,128,128,128,128,   --72db
				128,128,128,128,128,128,128,128,   --78db
				128,128,128,128,128,128,128,128,   --84db
				128,128,128,128,128,128,128,128,   --90db
				128,128,128,128,128,128,128,128,   --96db
				128,128,128,128,128,128,128,128,   --102db
			},
		},
		defog_strength_cntl = {
			mode = 0, --1:enable; 0:disable
			defog_strength = {
				7,5,4,3,
			}, --range:0-128
		},
		contrast_enhancement_input_output_config ={
			--ce_gamma = 4096, --unit=4096, for linear is 4096, for buildin is 4096 and for 2xHDR is 4916
			--ce_offset = 50, --unit=1, for linear is 0, for buildin is 50 and for 2xHDR is 100
		},
		blackwhite_mode = 0, --0:disable, 1:enable
		sharpen_strength_level = 6, --default=6, range:0-11
		mctf_strength_level = 6, --default=6 , range:0-11
		whitebalance_ratio = {
			whitebalance_r_ratio = 128,
			whitebalance_b_ratio = 128,
		},
		group_aaa_config = {
			awb_mode = 0, --0:merge all statistics to one channel; 1:run AWB in each channel, use weight to switch
			compensation_mode = 0, --0:disable; 1:static compensation;
									--2:dynamic compensation. For a group in N channels([VIN0, VIN1, VIN2, VIN3]), optimize N-1 overlap areas([VIN0, VIN1], [VIN1, VIN2], [VIN2, VIN3]);
									--3:dynamic compensation. Optimize all overlap areas for circular stitching
			static_compensation_wb_r_gain = 1024, --unit=1024, static compenstaion R gain
			static_compensation_wb_g_gain = 1024, --unit=1024, static compenstaion G gain
			static_compensation_wb_b_gain = 1024, --unit=1024, static compenstaion B gain
		},
	},
	awb_config = {
		awb_enable = 1,
		awb_environment = "automatic", --options: "indoor", "incandescent", "d4000", "d5000", "sunny", "cloudy", "flash", "fluorescent", "fluorescent_h", "underwater", "custom", "outdoor", "automatic"
		awb_mode = "automatic", --options: "automatic", "incandescent", "d4000", "d5000", "sunny", "cloudy", "flash", fluorescent", "fluorescent_h", "underwater", "custom", "outdoor"
		awb_method = "normal", --options: "normal", "manual", "grey_world"
		awb_failure_remedy = "fail_do_nothing", --options: "fail_do_nothing", "const_gain",
		--awb_speed = 128, --unit=1, rang:1-255, higher value mean higher AWB speed, default for linear is 128 while 160 for buildin and 2xHDR
		custom_gain = {
			r_gain = 0,
			g_gain = 0,
			b_gain = 0,
		},
		awb_calibration_infomation = {
			awb_calibration_thre_r = 500,
			awb_calibration_thre_b = 300,
			awb_calibration_shift_org_gain_0 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_org_gain_1 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_ref_gain_0 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_ref_gain_1 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
		},
	},
	ae_config = {
		ae_enable = 1, --0: disable AE; 1:enable AE
		--ae_speed_level = 5, --unit=1, range:0-8, 8 is the fastest, default for linear is 5 while 8 for buildin and 2xHDR
		--ae_auto_knee = 128, --range:0-255, default for linear and buildin is 128 while 64 for 2xHDR
		ae_target_ratio = 1024, --unit=1024, range:256-4096, 256 is 25%, 512 is 50%, 2048 is 200%
		ae_expo_ratio_first = 0, --0: old default expo method; 1: expo_ratio first; 2: long_shutter first
		ae_meter_config = {
			mode = 1, -- 0: spot, 1: center, 2: average, 3: customer, 4: group, load ae_metering_table
			meter_roi = { -- it will be loaded only when ae_metering_mode = 3 if channel's resolution is 4k or less than 4k, this table'size should be 12*8
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			},
			--[[
			meter_roi = { -- it will be loaded only when ae_metering_mode = 3; if channel's resolution is more than 4k, this table'size should be 24*16
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			},
			]]
		},

	},
}

channel_3 ={
	load_adj_data_mode = 0, --0:load default binary; 1:load customer aeb binary below
	adj_param_binary_file_name = "/usr/share/ambarella/idsp/adj_param.bin",

	load_aeb_data_mode = 0, --0:load default binary; 1:load customer aeb binary below
	aeb_param_binary_file_name = "/usr/share/ambarella/idsp/aeb_param.bin",

	load_cc_3d_data_mode = 0, --0:load default binary; 1:load customer cc_3d binary below
	cc_3d_01_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_01_param.bin",
	cc_3d_02_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_02_param.bin",
	cc_3d_03_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_03_param.bin",
	cc_3d_04_binary_file_name = "/usr/share/ambarella/idsp/cc_3d_04_param.bin",

	load_awb_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	awb_calibration_low_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/low_ct_awb.bin",
	awb_calibration_high_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/high_ct_awb.bin",
	load_sbp_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	sbp_calibration_binary_file_name = "/usr/share/ambarella/idsp/calibration/bad_pixel.bin",
	load_vignette_calibration_load_mode = 0, --0: don't load; 1:load low CCT and high CCT binary in default path; 
												--2:load customer low CCT and high CCT binary below
	vignette_calibration_low_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/low_ct_lens_shading.bin",
	vignette_calibration_high_ct_binary_file_name = "/usr/share/ambarella/idsp/calibration/high_ct_lens_shading.bin",
	load_ca_calibration_load_mode = 0, --0: don't load; 1:load default binary; 2:load customer binary below
	ca_calibration_binary_file_name = "/usr/share/ambarella/idsp/calibration/ca.bin",
	ca_calibration_compensation_ratio = 0, --0~1024, unit is 1024

	ir_proc_day_night_switch_enable = 0, --0:don't run the day and night switch; 1:run the day and night switch
	ir_proc_shield_warning_enable = 0, --0:don't run the shield warning; 1:run the shield warning
	ir_led_ctrl_enable = 0, --0:don't control the ir led; 1:control the ir led
	ir_proc_als_mode = 0, --0:rgbir sensor; 1:rgb sensor
	ir_proc_rgbir_config = {
		rgbir_day_to_night_threshold = 9500,
		rgbir_night_to_day_threshold = 19000,
		rgbir_day_to_night_sensitivity = 30,
		rgbir_night_to_day_sensitivity = 25,
	},
	ir_proc_rgb_config = {
		rgb_vis_ratio = 512,
		rgb_ir_mul_ratio = 1024,
		rgb_day_to_night_threshold_r = 280,
		rgb_day_to_night_threshold_b = 250,
		rgb_night_to_day_threshold_r = 450,
		rgb_night_to_day_threshold_b = 450,
		rgb_day_to_night_sensitivity = 30,
		rgb_night_to_day_sensitivity = 25,
		rgb_normalize_unit_r = 200,
		rgb_normalize_unit_b = 490,
	},
	light_intensity_base = 4000,
	light_intensity_strength = 50,

	use_amba_default_aaa_config = 0, --0:use 3A config in this lua; 1:bypass this lua and use default 3A config
	debug_log_level = 0, --ae=0x1, awb=0x2, af=0x4, parser=0x8, main=0x10, hdr=0x20, debug=0x40, group_aaa=0x80
	slow_shutter_ctrl = 0, --0: disable slow shutter; 1: enable slow shutter

	image_adjustment_config = {
		adj_enable = 1, --0: disable ADJ; 1:enable ADJ
		rgb2yuv_style = "tv", --options: "tv", "pc", "custom"
		img_property = {
			brightness = 0, --unit=1, range:-255-+255
			saturation = 64, --unit=64, range:0-255
			hue = 0, --unit=1, range:-15-+15
			contrast_config = {
				mode = 0,--0:curve based; 1:auto
				strength = 64, --unit=64, range:0-128, 128 means the greatest contrast
			},
		},
		sharpen_property = {
			cfa_noise_level_ratio = 64, --unit=8, range:24-192, lower value mean sharper effect
			cfa_extent_regular_ratio = 64, --unit=64
			both_max_change_ratio = 16, --unit=2, range:0-48, higher value mean sharper effect
			sharpen_CoringidxScale_ratio = 64, --unit=32, higher value mean sharper effect
			sharpen_fractionalBits = 3, --unit=1, range:1-3, lower value mean sharper effect
			asf_alpha_max_ratio = 64, --unit=64
			asf_level_str_adj_str_ratio = 64, --unit=64
			asf_directional_decide_ratio = 64, --unit=64
			final_sharpen_fir_specify_ratio = 64, --unit=64
			final_sharpen_fir_str_dir_ratio = 64, --unit=64
			final_sharpen_fir_str_iso_ratio = 64, --unit=64
			final_sharpen_sacle_coring_ratio = 64, --unit=64
		},
		mctf_property = {
			mctf_alpha_ratio = 64, --unit=8, range:24-256, lower value mean more dramatic effect
			mctf_threshold_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
			mctf_adv_iso_noise_level_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
			mctf_temporal_max_change_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
			motion_detect_noise_base_ratio = 64, --unit=16, range0-256, higher value mean more dramatic effect
		},
		contrast_enhancement_input_table_cntl = {
			mode = 1, --1:auto; 0:manual
			input_strength = 128, --unit 128 range:1-255
			input_table = {
				0,0,0,0,
			},
		},
		contrast_enhancement_output_table_cntl = {
			mode = 1, --1:auto; 0:manual
			output_strength = 128, --unit 128 range:1-255
			output_table = {
				0,0,0,
			},
		},
		contrast_enhancement_boost_table_cntl = {
			mode = 1, --1:auto; 0:manual
			boost_strength = {
				128,128,128,128,128,128,128,128,
			},
			boost_table = {
				0,0,
			},
		},
		gain_based_ce_boost_config = {
			mode = 0, --0:disable;1:enable
			boost_strength_table = {
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --0db
				128,128,128,128,128,128,128,128,   --6db
				128,128,128,128,128,128,128,128,   --12db
				128,128,128,128,128,128,128,128,   --18db
				128,128,128,128,128,128,128,128,   --24db
				128,128,128,128,128,128,128,128,   --30db
				128,128,128,128,128,128,128,128,   --36db
				128,128,128,128,128,128,128,128,   --42db
				128,128,128,128,128,128,128,128,   --48db
				128,128,128,128,128,128,128,128,   --54db
				128,128,128,128,128,128,128,128,   --60db
				128,128,128,128,128,128,128,128,   --66db
				128,128,128,128,128,128,128,128,   --72db
				128,128,128,128,128,128,128,128,   --78db
				128,128,128,128,128,128,128,128,   --84db
				128,128,128,128,128,128,128,128,   --90db
				128,128,128,128,128,128,128,128,   --96db
				128,128,128,128,128,128,128,128,   --102db
			},
		},
		defog_strength_cntl = {
			mode = 0, --1:enable; 0:disable
			defog_strength = {
				7,5,4,3,
			}, --range:0-128
		},
		contrast_enhancement_input_output_config ={
			--ce_gamma = 4096, --unit=4096, for linear is 4096, for buildin is 4096 and for 2xHDR is 4916
			--ce_offset = 50, --unit=1, for linear is 0, for buildin is 50 and for 2xHDR is 100
		},
		blackwhite_mode = 0, --0:disable, 1:enable
		sharpen_strength_level = 6, --default=6, range:0-11
		mctf_strength_level = 6, --default=6 , range:0-11
		whitebalance_ratio = {
			whitebalance_r_ratio = 128,
			whitebalance_b_ratio = 128,
		},
		group_aaa_config = {
			awb_mode = 0, --0:merge all statistics to one channel; 1:run AWB in each channel, use weight to switch
			compensation_mode = 0, --0:disable; 1:static compensation;
									--2:dynamic compensation. For a group in N channels([VIN0, VIN1, VIN2, VIN3]), optimize N-1 overlap areas([VIN0, VIN1], [VIN1, VIN2], [VIN2, VIN3]);
									--3:dynamic compensation. Optimize all overlap areas for circular stitching
			static_compensation_wb_r_gain = 1024, --unit=1024, static compenstaion R gain
			static_compensation_wb_g_gain = 1024, --unit=1024, static compenstaion G gain
			static_compensation_wb_b_gain = 1024, --unit=1024, static compenstaion B gain
		},
	},
	awb_config = {
		awb_enable = 1,
		awb_environment = "automatic", --options: "indoor", "incandescent", "d4000", "d5000", "sunny", "cloudy", "flash", "fluorescent", "fluorescent_h", "underwater", "custom", "outdoor", "automatic"
		awb_mode = "automatic", --options: "automatic", "incandescent", "d4000", "d5000", "sunny", "cloudy", "flash", fluorescent", "fluorescent_h", "underwater", "custom", "outdoor"
		awb_method = "normal", --options: "normal", "manual", "grey_world"
		awb_failure_remedy = "fail_do_nothing", --options: "fail_do_nothing", "const_gain",
		--awb_speed = 128, --unit=1, rang:1-255, higher value mean higher AWB speed, default for linear is 128 while 160 for buildin and 2xHDR
		custom_gain = {
			r_gain = 0,
			g_gain = 0,
			b_gain = 0,
		},
		awb_calibration_infomation = {
			awb_calibration_thre_r = 500,
			awb_calibration_thre_b = 300,
			awb_calibration_shift_org_gain_0 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_org_gain_1 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_ref_gain_0 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
			awb_calibration_shift_ref_gain_1 = {
				r_gain = 1024,
				g_gain = 1024,
				b_gain = 1024,
			},
		},
	},
	ae_config = {
		ae_enable = 1, --0: disable AE; 1:enable AE
		--ae_speed_level = 5, --unit=1, range:0-8, 8 is the fastest, default for linear is 5 while 8 for buildin and 2xHDR
		--ae_auto_knee = 128, --range:0-255, default for linear and buildin is 128 while 64 for 2xHDR
		ae_target_ratio = 1024, --unit=1024, range:256-4096, 256 is 25%, 512 is 50%, 2048 is 200%
		ae_expo_ratio_first = 0, --0: old default expo method; 1: expo_ratio first; 2: long_shutter first
		ae_meter_config = {
			mode = 1, -- 0: spot, 1: center, 2: average, 3: customer, 4: group, load ae_metering_table
			meter_roi = { -- it will be loaded only when ae_metering_mode = 3 if channel's resolution is 4k or less than 4k, this table'size should be 12*8
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			},
			--[[
			meter_roi = { -- it will be loaded only when ae_metering_mode = 3; if channel's resolution is more than 4k, this table'size should be 24*16
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
				1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			},
			]]
		},

	},
}
