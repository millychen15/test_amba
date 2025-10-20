/*
 *  img_flow_func.h
 *
 * History:
 *   Jan 7, 2019 - [thuang] created file
 *
 * Copyright (c) 2019 Ambarella International LP
 *
 * This file and its contents ("Software") are protected by intellectual
 * property rights including, without limitation, U.S. and/or foreign
 * copyrights. This Software is also the confidential and proprietary
 * information of Ambarella International LP and its licensors. You may not use, reproduce,
 * disclose, distribute, modify, or otherwise prepare derivative works of this
 * Software or any portion thereof except pursuant to a signed license agreement
 * or nondisclosure agreement with Ambarella International LP or its authorized affiliates.
 * In the absence of such an agreement, you agree to promptly notify and return
 * this Software to Ambarella International LP
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF NON-INFRINGEMENT,
 * MERCHANTABILITY, AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL AMBARELLA INTERNATIONAL LP OR ITS AFFILIATES BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; COMPUTER FAILURE OR MALFUNCTION; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 */

#ifndef IMG_FLOW_FUNC_H
#define IMG_FLOW_FUNC_H

#include <stdio.h>
#ifdef AMBA_AMYOC_BUILD
#include <board_config.h>
#else
#include <config.h>
#endif
#include <stdint.h>

#include "img_flow_api.h"
#include "img_generic_arch.h"

#ifndef IMG_FLOW_MAX
#define IMG_FLOW_MAX(a,b) ((a)>(b)?(a):(b))
#endif

#ifndef IMG_FLOW_MIN
#define IMG_FLOW_MIN(a,b) ((a)<(b)?(a):(b))
#endif

#ifndef IMG_FLOW_CHECK_LIMIT
#define IMG_FLOW_CHECK_LIMIT(x,low,high) IMG_FLOW_MAX((low), IMG_FLOW_MIN((x), (high)))
#endif

#ifndef IMG_FLOW_NEAR
#define IMG_FLOW_NEAR(x,a,b) do{\
		if(a > b){\
			x = (x>((a+b)/2))?a:b;\
		}\
	}while(0)
#endif

#define AAA_BINARY_PATH "/tmp/aaa_config.bin"
#define	IMGPROC_AISP_PARAM_PATH	"/usr/share/ambarella/idsp/aisp"
#define	IMGPROC_LITENN_PARAM_PATH	"/usr/share/ambarella/idsp/lite_nn"
#define	CALIB_DATA_PATH	"/usr/share/ambarella/idsp/calibration"
#define MAX_VIG_BIN_NUM	(2)
#define VIG_LOW_IDX		(0)
#define VIG_HIGH_IDX	(1)

#define IF_BRIGHTNESS_MIN           (-255)  /*!<minimum of brightness */
#define IF_BRIGHTNESS_MAX           (255)   /*!<maximum of brightness */
#define IF_SATURATION_MIN           (0)     /*!<minimum of saturation */
#define IF_SATURATION_MAX           (255)   /*!<minimum of saturation */
#define IF_SATURATION_UNIT          (64)    /*!<unit of saturation */
#define IF_HUE_MIN                  (-15)   /*!<minimum of hue */
#define IF_HUE_MAX                  (15)    /*!<maximum of hue */
#define IF_CONTRAST_MIN             (0)     /*!<minimum of contrast */
#define IF_CONTRAST_MAX             (128)   /*!<maximum of contrast */
#define IF_SHARPEN_STRENGTH_MIN     (0)     /*!<minimum of sharpen strength */
#define IF_SHARPEN_STRENGTH_MAX     (11)    /*!<minimum of sharpen strength */
#define IF_MCTF_STRENGTH_MIN        (0)     /*!<minimum of mctf strength */
#define IF_MCTF_STRENGTH_MAX        (11)    /*!<maximum of mctf strength */
#define IF_DEFOG_STRENGTH_MIN       (0)     /*!<minimum of defog strength */
#define IF_DEFOG_STRENGTH_MAX       (128)   /*!<maximum of defog strength */

typedef struct{
	char sensor_name_char[16];
	char app_char[16];
	char isp_pipeline_char[16];
	char flow_type_char[16];
	char vin_type_char[16];
	char file_type_char[16];
}filenames;

typedef struct {
	u32 sensor_id;
	const char *name;
}sensor_t;

typedef struct {
	u32 rgbir_day_to_night_threshold;
	u32 rgbir_night_to_day_threshold;
	u32 rgbir_day_to_night_sensitivity;
	u32 rgbir_night_to_day_sensitivity;
}ir_proc_rgbir_config_t;

typedef struct {
	u32 rgb_vis_ratio;
	u32 rgb_ir_mul_ratio;
	u32 rgb_day_to_night_threshold_r;
	u32 rgb_day_to_night_threshold_b;
	u32 rgb_night_to_day_threshold_r;
	u32 rgb_night_to_day_threshold_b;
	u32 rgb_day_to_night_sensitivity;
	u32 rgb_night_to_day_sensitivity;
	u32 rgb_normalize_unit_r;
	u32 rgb_normalize_unit_b;
}ir_proc_rgb_config_t;

typedef struct{
	char adj_path[IF_FILE_NAME_SIZE];
	char aeb_path[IF_FILE_NAME_SIZE];
	char awb_cali_low_ct_path[IF_FILE_NAME_SIZE];
	char awb_cali_high_ct_path[IF_FILE_NAME_SIZE];
	char bpc_cali_path[IF_FILE_NAME_SIZE];
	char vignette_cali_low_ct_path[IF_FILE_NAME_SIZE];
	char vignette_cali_high_ct_path[IF_FILE_NAME_SIZE];
	char ca_cali_path[IF_FILE_NAME_SIZE];
	char aisp_nn_path[IF_FILE_NAME_SIZE];
	char aisp_key_path[IF_FILE_NAME_SIZE];
	char aisp_digest_path[IF_FILE_NAME_SIZE];
	char aisp_cert_path[IF_FILE_NAME_SIZE];
	char aisp_config_path[IF_FILE_NAME_SIZE];
	char cc_3d_path[4][IF_FILE_NAME_SIZE];

	u8 load_cc_3d_data_mode;
	u8 reserved;
	u8 load_adj_data_mode;
	u8 load_aeb_data_mode;
	u8 load_awb_cali_load_mode;
	u8 load_bpc_cali_load_mode;
	u8 load_vignette_cali_load_mode;
	u8 load_ca_cali_load_mode;
	u16 ca_cali_compensation_ratio;
	u8 use_amba_default_aaa_cfg;
	u8 debug_log_level;
	ae_config_t lua_ae_cfg;
	awb_config_t lua_awb_cfg;
	api_adj_stuff_t lua_adj_stuff;

	u8 slow_shutter_ctrl;
	u8 dc_iris_ctrl;
	u8 ir_proc_day_night_switch_enable;
	u8 ir_proc_shield_warning_enable;
	u8 ir_led_ctrl_enable;
	u8 ir_proc_als_mode;
	u8 load_aisp_nn_data_mode;
	u8 load_aisp_key_data_mode;
	u8 load_aisp_digest_data_mode;
	u8 load_aisp_cert_data_mode;
	u8 load_aisp_config_mode;
	u8 reversed8[5];
	u32 light_intensity_base;
	u32 light_intensity_strength;
	u32 ir_switch_master_id;
	u32 reversed32;
	ir_proc_rgbir_config_t lua_ir_proc_rgbir_cfg;
	ir_proc_rgb_config_t lua_ir_proc_rgb_cfg;
}iq_config_t;

typedef struct{
	int lua_version;
	int lua_mod;
	u8 amage_server_enable;
	u8 preload_enable;
	u8 ir_proc_enable;
	u8 statis_zero_copy_enable;
	iq_config_t iq_cfg[CONFIG_AMBARELLA_MAX_CHANNEL_NUM];
}lua_iq_config_t;

void wait_irq_count(int num);
int collect_def_param_binfile(img_gen_info_t *p_img_flow_info);
int load_binary_file(img_gen_info_t *p_img_flow_info,u8 boot_mode);
int parser_iq_config(const char *lua_file, lua_iq_config_t *lua_config, int chan_num);
int write_algo_config_to_file(ae_config_t* p_ae_cfg, awb_config_t* p_awb_cfg, api_adj_stuff_t* p_adj_cfg, const char *lua_file);
int dump_aaa_param(const char* filename, int chan_num);
//uint32_t compute_crc32(const void *buf, uint32_t size);
int get_adj_version_info(img_gen_info_t *p_img_flow_info, img_version_t *p_adj_version, int chan_id);
int get_aeb_version_info(img_gen_info_t *p_img_flow_info, img_version_t *p_aeb_version, int chan_id);
int set_ae_line(img_gen_ae_line_param* p_ae_line_param, int chan_id);
int ae_line_check(ae_lines_config_t* p_ae_line_config);
int set_aeb_ae_line_param(img_gen_ae_line_param* p_ae_line_param,int chan_id);
int get_aeb_ae_line_param(img_gen_ae_line_param* p_ae_line_param,int chan_id);
int set_current_ae_line_param(img_gen_ae_line_param* p_ae_line_param,int chan_id);
int get_current_ae_line_param(img_gen_ae_line_param* p_ae_line_param,int chan_id);
int set_vin_framerate(int fd_iav, struct vindev_fps *vsrc_fps);
int write_lua_header(FILE *out);
int write_algo_config_to_lua(FILE *out, ae_config_t* p_ae_cfg, awb_config_t* p_awb_cfg, api_adj_stuff_t* p_adj_cfg, int chan_id);
int get_input_table_num(int* input_table_num);
int get_output_table_num(int* output_table_num);
int get_boost_table_num(int* boost_table_num);

int init_product_info(product_info_t *product_info);

#endif
