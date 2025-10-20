/*
 * img_flow_load_binary.c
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <basetypes.h>

#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include "basetypes.h"

#include "iav_common.h"
#include "iav_vin_ioctl.h"
#include "iav_ioctl.h"
//#include "iav_fastboot.h"

#include "img_struct_arch.h"
#include "img_api_arch.h"
#include "img_flow_func.h"
#include "img_flow_api.h"
#include "img_flow_calibration.h"
#include "img_generic_arch.h"
#include "AmbaDSP_ImgUtility.h"

#define	READ_ALIGN(value, align)		((value + align -1) / align * align)

static lua_iq_config_t g_lua_iq_config;
char g_lua_file[IF_FILE_NAME_SIZE];

extern const sensor_t amba_3a_supported_sensors[];
extern int get_amba_3a_supported_sensor_list_size();
extern void ae_config_dump(ae_config_t* p_ae_cfg,u32 vin_chan_index);
extern void awb_config_dump(awb_config_t* p_awb_cfg, u32 vin_chan_index);
extern int adj_api_config_dump(api_adj_stuff_t* p_adj_cfg,int vin_index);
extern void aeb_output_dump(aaa_output_t* pre_aaa_output, u32 index);
extern void main_load_aeb_pre_config(int vin_index,ae_config_t* p_ae_cfg,awb_config_t* p_awb_cfg,api_adj_stuff_t* p_adj_stuff);

static int prepare_def_adj_bin(img_gen_chan_pkg_t *p_flow_chan_pkg,u8 load_data_mode,filenames *p_name, char *file, size_t size)
{
	int reval =0;

	img_config_info_t *img_cfg = &p_flow_chan_pkg->img_cfg;
	if(load_data_mode ==1){
		if (access(file, 0) < 0) {
			printf("Error:Can't find specified adj file:%s\n",file);
			reval =-1;
		}
	}else if(load_data_mode==0){
		if(img_cfg->img_vin_type == YUV_INPUT) {
			snprintf(file, size, "%s/%s/adj_params/yuv_input.%s.adj_param.%s.bin",
				IMGPROC_PARAM_PATH, p_name->app_char,p_name->isp_pipeline_char,p_name->app_char);
		}else{
			if(img_cfg->flow_ctrl_info.is_tml_proc_flag){
				snprintf(file, size, "%s/%s/adj_params/%s.%s.adj_param.%s.bin",
					IMGPROC_PARAM_PATH, p_name->app_char,p_name->sensor_name_char,
					p_name->isp_pipeline_char,p_name->app_char);
			}else{
				switch(img_cfg->img_virtual_type){
					case INPUT_VIRTUAL_RGBIR_2IR:
						snprintf(file, size, "%s/%s/adj_params/%s.rgbir2ir.%s.%s.adj_param.%s.bin",
							IMGPROC_PARAM_PATH, p_name->app_char,p_name->sensor_name_char,
							p_name->flow_type_char,p_name->isp_pipeline_char,p_name->app_char);
						break;
					case INPUT_VIRTUAL_RGBIR_2RGBIR:
						snprintf(file, size, "%s/%s/adj_params/%s.rgbir2rgb.%s.%s.adj_param.%s.bin",
							IMGPROC_PARAM_PATH, p_name->app_char,p_name->sensor_name_char,
								p_name->flow_type_char,p_name->isp_pipeline_char,p_name->app_char);
						break;
					case INPUT_REAL_MODE:
					default:
						snprintf(file, size, "%s/%s/adj_params/%s.%s.%s.%s.adj_param.%s.bin",
							IMGPROC_PARAM_PATH, p_name->app_char,p_name->sensor_name_char,p_name->vin_type_char,
								p_name->flow_type_char,p_name->isp_pipeline_char,p_name->app_char);
						break;
				}
			}
		}
		if (access(file, 0) < 0) {
			printf("Warning:Can't find file:%s\n",file);
			snprintf(file, size, "%s/default/default.%s.adj_param.bin",IMGPROC_PARAM_PATH,p_name->isp_pipeline_char);
			printf("trying to load default one:%s!\n",file);
			if (access(file, 0) < 0) {
				printf("Error:Can't find default file:%s\n",file);
				reval =-1;
			}
		} else {
			IFA_INFO("Load ADJ file: %s\n", file);
		}
	}else{
		printf("Not supported!\n");
		reval =-1;
	}
	return reval;
}

static int prepare_def_aeb_bin(img_gen_chan_pkg_t *p_flow_chan_pkg,u8 load_data_mode,filenames *p_name, char *file, size_t size)
{
	int reval =0;
	img_config_info_t *img_cfg = &p_flow_chan_pkg->img_cfg;

	if(load_data_mode ==1){
		if (access(file, 0) < 0) {
			printf("Error:Can't find specified aeb file:%s\n",file);
			reval =-1;
		}
	}else if(load_data_mode ==0){
		if(img_cfg->img_vin_type == YUV_INPUT) {
			snprintf(file, size, "%s/%s/adj_params/yuv_input.aeb_param.%s.bin",
				IMGPROC_PARAM_PATH, p_name->app_char,p_name->app_char);
		}else{
			if(img_cfg->flow_ctrl_info.is_tml_proc_flag){
				snprintf(file, size, "%s/%s/adj_params/%s.aeb_param.%s.bin", IMGPROC_PARAM_PATH,
					p_name->app_char,p_name->sensor_name_char,p_name->app_char);
			}else{
				switch(img_cfg->img_virtual_type){
					case INPUT_VIRTUAL_RGBIR_2IR:
						snprintf(file, size, "%s/%s/adj_params/%s.rgbir2ir.aeb_param.%s.bin", IMGPROC_PARAM_PATH,
							p_name->app_char,p_name->sensor_name_char,p_name->app_char);

						break;
					case INPUT_VIRTUAL_RGBIR_2RGBIR:
						snprintf(file, size, "%s/%s/adj_params/%s.rgbir2rgb.aeb_param.%s.bin", IMGPROC_PARAM_PATH,
							p_name->app_char,p_name->sensor_name_char,p_name->app_char);
						break;
					case INPUT_REAL_MODE:
					default:
						snprintf(file, size, "%s/%s/adj_params/%s.%s.aeb_param.%s.bin", IMGPROC_PARAM_PATH,
							p_name->app_char,p_name->sensor_name_char,p_name->vin_type_char,p_name->app_char);
						break;
				}
			}
		}
		if (access(file, 0) < 0) {
			printf("Warning:Can't find file:%s\n",file);
			snprintf(file, size, "%s/default/default.aeb_param.bin",IMGPROC_PARAM_PATH);
			printf("trying to load default one:%s!\n",file);
			if (access(file, 0) < 0) {
				printf("Error:Can't find default file:%s\n",file);
				reval =-1;
			}
		} else {
			IFA_INFO("Load AEB file: %s\n", file);
		}
	}else{
		printf("Not supported!\n");
		reval =-1;
	}
	return reval;
}

static int prepare_def_cc_3d_bin(img_gen_chan_pkg_t *p_flow_chan_pkg,
	u8 load_data_mode, filenames* p_name, char *file, size_t size, u8 id)
{
	int reval =0;
	img_config_info_t *img_cfg = &p_flow_chan_pkg->img_cfg;

	if(load_data_mode == 1){
		if(access(file, 0) < 0){
			printf("Error:Can't find specified CC_3D file:%s\n", file);
			reval = -1;
		}
	}else if(load_data_mode == 0){
		if(img_cfg->img_vin_type == YUV_INPUT) {
			snprintf(file, size, "%s/%s/cc_bins/yuv_input.3D.bin", IMGPROC_PARAM_PATH, p_name->app_char);
		}else{
			if(img_cfg->flow_ctrl_info.is_tml_proc_flag){//fix me
				snprintf(file, size,"%s/%s/cc_bins/tml.3D.%s.bin", IMGPROC_PARAM_PATH, p_name->app_char, p_name->app_char);
			}else{
				snprintf(file, size, "%s/%s/cc_bins/%s.%s.0%d_3D.%s.bin", IMGPROC_PARAM_PATH, p_name->app_char,
					p_name->sensor_name_char,p_name->vin_type_char, (id - FILE_CC_3D_0 + 1), p_name->app_char);
			}
		}
		if(access(file, 0) < 0){
			printf("Warning:Can't find file:%s\n", file);
			snprintf(file, size, "%s/default/default.3D.bin", IMGPROC_PARAM_PATH);
			printf("trying to load default one:%s!\n", file);
			if(access(file, 0) < 0){
				printf("Error:Can't find default file:%s\n", file);
				reval = -1;
			}
		}
	}else{
		printf("Not supported!\n");
		reval = -1;
	}

	return reval;
}

static int prepare_def_cali_bin()
{

	return 0;
}

static int prepare_def_vignette_cali_bin(img_gen_chan_pkg_t *p_flow_chan_pkg,
	u8 load_data_mode, u8 chan_id, char *file, size_t size, u8 id)
{
	int reval =0;
	img_config_info_t *img_cfg = &p_flow_chan_pkg->img_cfg;

	if(load_data_mode == 2){
		if(access(file, 0) < 0){
			printf("Error:Can't find specified vignette calibration file:%s\n", file);
			reval = -1;
		}
	}else if(load_data_mode == 1){
		if(id == FILE_VIGNETTE_LOW){
			snprintf(file, size,"%s/vin%d_%ux%u_cali_low_ct_lens_shading.bin", CALIB_DATA_PATH,
				chan_id, img_cfg->raw_width, img_cfg->raw_height);
		}
		if(id == FILE_VIGNETTE_HIGH){
			snprintf(file, size,"%s/vin%d_%ux%u_cali_high_ct_lens_shading.bin", CALIB_DATA_PATH,
				chan_id, img_cfg->raw_width, img_cfg->raw_height);
		}
	}else if(load_data_mode == 0){
		file = NULL;
	}else{
		printf("Not supported!\n");
		reval = -1;
	}

	return reval;
}

static int get_sensor_name(img_gen_chan_pkg_t *p_flow_chan_pkg,char* name,size_t size)
{
	u32 sensor_id =p_flow_chan_pkg->vin_aaa_info.sensor_id;
	img_config_info_t* p_img_cfg=&p_flow_chan_pkg->img_cfg;
	int has_sensor = 0;
	int sensor_list_size =get_amba_3a_supported_sensor_list_size();
	for(int i=0;i<sensor_list_size;i++){
		if(sensor_id == amba_3a_supported_sensors[i].sensor_id){
			strncpy(name, amba_3a_supported_sensors[i].name, size - 1);
			has_sensor = 1;
			break;
		}
	}
	if(!has_sensor){
		if (p_img_cfg->img_vin_type == YUV_INPUT) {
			snprintf(name, size, "yuv_input");
		} else {
			IFA_ERROR("Unknown sensor id [0x%x]!\n",sensor_id);
		}
	}
	return 0;
}

static int get_vin_type_name(img_gen_chan_pkg_t *p_flow_chan_pkg,char* name,size_t size)
{
	if(p_flow_chan_pkg->img_cfg.flow_ctrl_info.is_tml_proc_flag){
		return 0;
	}
	switch(p_flow_chan_pkg->img_cfg.img_vin_type){
		case SENSOR_INPUT_RGB_RAW:
			snprintf(name, size,"rgb");
			break;
		case SENSOR_INPUT_RGBIR:
			snprintf(name, size,"rgbir");
			break;
		case SENSOR_INPUT_RCCC:
			snprintf(name, size,"rccc");
			break;
		case SENSOR_INPUT_RCCB:
			snprintf(name, size,"rccb");
			break;
		case SENSOR_INPUT_MONO:
			snprintf(name, size,"mono");
			break;
		case YUV_INPUT:
			break;
		default:
			printf("undefined img_vin_type\n");
			break;
	}

	return 0;
}

static int get_aaa_flow_name(img_gen_chan_pkg_t *p_flow_chan_pkg,char* name,size_t size)
{
	if(p_flow_chan_pkg->img_cfg.flow_ctrl_info.is_tml_proc_flag){
		return 0;
	}
	switch(p_flow_chan_pkg->img_cfg.amba_aaa_flow_type){
		case AMBA_AAA_FLOW_FOR_LINEAR:
			snprintf(name, size,"linear");
			break;
		case AMBA_AAA_FLOW_FOR_AR_BUILDIN_WDR:
			snprintf(name, size,"buildin");
			break;
		case AMBA_AAA_FLOW_FOR_2X_GAIN_HDR:
			snprintf(name, size,"dcg_2xhdr");
			break;
		case AMBA_AAA_FLOW_FOR_2X_SHUTTER_HDR:
		case AMBA_AAA_FLOW_FOR_DUAL_GAIN_CMPR_VS_HDR:
			snprintf(name, size,"2xhdr");
			break;
		case AMBA_AAA_FLOW_FOR_3X_SHUTTER_HDR:
			snprintf(name, size,"3xhdr");
			break;
		case AMBA_AAA_FLOW_FOR_DUAL_GAIN_VS_HDR:
			printf("to be supported\n");
			break;
		default:
			printf("undefined amba_aaa_flow_type\n");
			break;
	}

	return 0;
}

static int get_isp_pipeline_name(img_gen_chan_pkg_t *p_flow_chan_pkg,char* name,size_t size)
{
	switch (p_flow_chan_pkg->img_cfg.isp_pipeline) {
		case ISP_PIPELINE_ADV_LISO:
			snprintf(name, size,"aliso");
			break;
		case ISP_PIPELINE_LISO:
			snprintf(name, size,"liso");
			break;
		case ISP_PIPELINE_FUSION:
			snprintf(name, size,"fusion");
			break;
		case ISP_PIPELINE_HISO:
		case ISP_PIPELINE_CLISO:
		case ISP_PIPELINE_MID_LISO:
			printf("to be supported\n");
			break;
		case ISP_PIPELINE_NN:
			snprintf(name, size,"aisp");
			break;
		default:
			printf("undefined isp_pipeline type\n");
			break;
	}
	return 0;
}

static int get_file_type_name(int file_id,char* name,size_t size)
{
	switch(file_id){
		case FILE_ADJ:
			snprintf(name, size,"adj");
			break;
		case FILE_AEB:
			snprintf(name, size,"aeb");
			break;
		case FILE_AAA_CFG:
			snprintf(name, size,"aaa_cfg");
			break;
		case FILE_CALI:
			snprintf(name, size,"img_cali");
			break;
		case FILE_LEN:
			snprintf(name, size,"lens");
			break;
		case FILE_CC_REG:
			snprintf(name, size,"cc_reg");
			break;
		case FILE_CC_3D_0:
		case FILE_CC_3D_1:
		case FILE_CC_3D_2:
		case FILE_CC_3D_3:
			snprintf(name, size,"cc_3d");
			break;
		case FILE_AISP_NN:
			snprintf(name, size,"nn");
			break;
		case FILE_AISP_CONFIG:
		case FILE_AISP_KEY:
		case FILE_AISP_DIGEST:
		case FILE_AISP_CERT:
		case FILE_VIGNETTE_LOW:
		case FILE_VIGNETTE_HIGH:
			break;
		default:
			printf("undefined file_id=%d\n", file_id);
			break;
	}

	return 0;
}

static int get_application_profile_name(img_gen_chan_pkg_t *p_flow_chan_pkg,char* name,size_t size)
{
	switch(p_flow_chan_pkg->img_cfg.app_img_profile){
		case APP_IMG_PROFILE_IPC:
			snprintf(name, size, "ipc");
			break;
		case APP_IMG_PROFILE_DMS:
			snprintf(name, size, "dms");
			break;
		case APP_IMG_PROFILE_BWC:
			snprintf(name, size, "bwc");
			break;
		case APP_IMG_PROFILE_ADAS:
			snprintf(name, size, "adas");
			break;
		case APP_IMG_PROFILE_ITS:
			snprintf(name, size, "its");
			break;
		case APP_IMG_PROFILE_DVR:
			snprintf(name, size, "dvr");
			break;
		case APP_IMG_PROFILE_OMC:
			snprintf(name, size, "omc");
			break;
		case APP_IMG_PROFILE_EMIRROR:
			snprintf(name, size, "emirror");
			break;
		case APP_IMG_PROFILE_STEREO:
			snprintf(name, size, "stereo");
			break;
		case APP_IMG_PROFILE_ROBOT:
			snprintf(name, size, "robot");
			break;
		case APP_IMG_PROFILE_ACC:
			snprintf(name, size, "acc");
			break;
		default:
			printf("undefined application type\n");
			break;
	}
	return 0;
}

int get_iq_config_lua(const char* lua_file, lua_iq_config_t* p_lua_cfg,int chan_num)
{
	int reval =-1;
	reval=parser_iq_config(lua_file,p_lua_cfg,chan_num);
	if(reval<0){
		printf("parser_iq_config failed\n");
	}

	return reval;
}

static int load_iq_config_lua(img_gen_info_t *p_img_flow_info,lua_iq_config_t* p_lua_cfg)
{
	int reval =0;
	u32 chan_index=0;
	u32 vin_chan_num =p_img_flow_info->chan_num;
	img_config_info_t* p_img_config =NULL;

	for(chan_index=0;chan_index<vin_chan_num;chan_index++){
		awb_config_t* p_awb_cfg =&p_lua_cfg->iq_cfg[chan_index].lua_awb_cfg;
		ae_config_t* p_ae_cfg=&p_lua_cfg->iq_cfg[chan_index].lua_ae_cfg;
		api_adj_stuff_t* p_adj_cfg=&p_lua_cfg->iq_cfg[chan_index].lua_adj_stuff;
		awb_config_dump(p_awb_cfg,chan_index);
		ae_config_dump(p_ae_cfg,chan_index);
		adj_api_config_dump(p_adj_cfg,chan_index);
		p_img_config =&p_img_flow_info->flow_chan_pkg[chan_index].img_cfg;
		if(p_img_config->img_vin_type ==SENSOR_INPUT_MONO){
			printf("Warning:SENSOR_INPUT_MONO, force to disable awb!!!\n");
			p_awb_cfg->api_awb_stuff.awb_enable =0;//no awb for MONO
			p_awb_cfg->awb_pre_init_point.r_gain =1024;
			p_awb_cfg->awb_pre_init_point.g_gain =1024;
			p_awb_cfg->awb_pre_init_point.b_gain =1024;
			p_awb_cfg->awb_pre_ratio =1;
			main_load_aeb_pre_config(chan_index,p_ae_cfg,p_awb_cfg,p_adj_cfg);
		}
	}
	if (access(LUA_FILE_PATH, 0) < 0) {
		if (access(g_lua_file, 0) < 0) {
			printf("Error:Can't find iq config lua file:%s\n",g_lua_file);
			reval =-1;
		}else{
			reval=get_iq_config_lua(g_lua_file,p_lua_cfg,vin_chan_num);
		}
	}else{
		reval=get_iq_config_lua(LUA_FILE_PATH,p_lua_cfg,vin_chan_num);
	}

	return reval;
}

static int prepare_aisp_key_bin(img_gen_chan_pkg_t *p_flow_chan_pkg,u8 load_data_mode, char *file, size_t size)
{
	int reval =0;
	img_config_info_t *img_cfg = &p_flow_chan_pkg->img_cfg;

	if(img_cfg->isp_pipeline == ISP_PIPELINE_NN) {
		if(load_data_mode ==1){
			if (access(file, 0) < 0) {
				printf("Error:Can't find specified AISP key binary file:%s\n",file);
				reval =-1;
			}
		}else if(load_data_mode ==0){
			snprintf(file, size, "%s/%s", IMGPROC_AISP_PARAM_PATH,"dev_encrypt_pek.bin");
			if (access(file, 0) < 0) {
				printf("Error:Can't find default file:%s\n",file);
				reval =-1;
			}
		}
	}

	return reval;
}
static int prepare_aisp_digest_bin(img_gen_chan_pkg_t *p_flow_chan_pkg,u8 load_data_mode, char *file, size_t size)
{
	int reval =0;
	img_config_info_t *img_cfg = &p_flow_chan_pkg->img_cfg;

	if(img_cfg->isp_pipeline == ISP_PIPELINE_NN) {

		if(load_data_mode ==1){
			if (access(file, 0) < 0) {
				printf("Error:Can't find specified AISP digest binary file:%s\n",file);
				reval =-1;
			}
		}else if(load_data_mode ==0){
			snprintf(file, size, "%s/%s", IMGPROC_AISP_PARAM_PATH,"dev_encrypt_pek.digest");
			if (access(file, 0) < 0) {
				printf("Error:Can't find default file:%s\n",file);
				reval =-1;
			}
		}
	}

	return reval;
}

static int prepare_aisp_cert_bin(img_gen_chan_pkg_t *p_flow_chan_pkg,u8 load_data_mode, char *file, size_t size)
{
	int reval =0;
	img_config_info_t *img_cfg = &p_flow_chan_pkg->img_cfg;

	if(img_cfg->isp_pipeline == ISP_PIPELINE_NN) {

		if(load_data_mode ==1){
			if (access(file, 0) < 0) {
				printf("Error:Can't find specified AISP digest binary file:%s\n",file);
				reval =-1;
			}
		}else if(load_data_mode ==0){
			snprintf(file, size, "%s/%s", IMGPROC_AISP_PARAM_PATH,"license_cert.bin");
			if (access(file, 0) < 0) {
				printf("Error:Can't find default file:%s\n",file);
				reval =-1;
			}
		}
	}

	return reval;
}

static int prepare_aisp_nn_bin(filenames* p_name,img_gen_chan_pkg_t *p_flow_chan_pkg, u8 load_data_mode,char *file, size_t size)
{
	int reval =0;
	img_config_info_t *img_cfg = &p_flow_chan_pkg->img_cfg;

	if(img_cfg->isp_pipeline == ISP_PIPELINE_NN) {

		if(load_data_mode ==1){
			if (access(file, 0) < 0) {
				printf("Error:Can't find specified AISP aeb file:%s\n",file);
				reval =-1;
			}
		}else if(load_data_mode ==0){
			snprintf(file, size, "%s/%s_%s_%dx%d_%s.bin", IMGPROC_AISP_PARAM_PATH,
				"aisp",p_name->vin_type_char,
				img_cfg->raw_width,img_cfg->raw_height,p_name->file_type_char);
			if (access(file, 0) < 0) {
				printf("Error:Can't find default file:%s\n",file);
				reval =-1;
			}
		}
	}

	return reval;
}

static int prepare_aisp_config_lua(filenames* p_name,img_gen_chan_pkg_t *p_flow_chan_pkg, u8 load_data_mode,char *file, size_t size)
{
	int reval =0;
	img_config_info_t *img_cfg = &p_flow_chan_pkg->img_cfg;

	if(img_cfg->isp_pipeline == ISP_PIPELINE_NN) {

		if(load_data_mode ==1){
			if (access(file, 0) < 0) {
				printf("Error:Can't find specified AISP config file:%s\n",file);
				reval =-1;
			}
		}else if(load_data_mode ==0){
			snprintf(file, size, "%s/%s/%s_%dx%d_%s_%s.lua", IMGPROC_PARAM_PATH,"aisp",
				"aisp",img_cfg->raw_width,img_cfg->raw_height, p_name->flow_type_char,"config");
			if (access(file, 0) < 0) {
				printf("Error:Can't find default file:%s\n",file);
				reval =-1;
			}
		}
	}

	return reval;
}

static int get_binfile_name(img_gen_chan_pkg_t *p_flow_chan_pkg,u8 chan_id)
{
	u8 file_id =0;
	filenames name;
	bin_file_t *p_file_data = NULL;
	get_sensor_name(p_flow_chan_pkg,name.sensor_name_char,sizeof(name.sensor_name_char));
	get_isp_pipeline_name(p_flow_chan_pkg, name.isp_pipeline_char,sizeof(name.isp_pipeline_char));
	get_aaa_flow_name(p_flow_chan_pkg, name.flow_type_char,sizeof(name.flow_type_char));
	get_vin_type_name(p_flow_chan_pkg, name.vin_type_char,sizeof(name.vin_type_char));
	get_application_profile_name(p_flow_chan_pkg,name.app_char,sizeof(name.app_char));

	for (file_id = 0; file_id < FILE_TYPE_NUM; file_id++) {
		u8 load_adj_mode=g_lua_iq_config.iq_cfg[chan_id].load_adj_data_mode;
		u8 load_aeb_mode=g_lua_iq_config.iq_cfg[chan_id].load_aeb_data_mode;

		u8 load_aisp_mode = g_lua_iq_config.iq_cfg[chan_id].load_aisp_nn_data_mode;
		u8 load_aisp_key_mode = g_lua_iq_config.iq_cfg[chan_id].load_aisp_key_data_mode;
		u8 load_aisp_digest_mode = g_lua_iq_config.iq_cfg[chan_id].load_aisp_digest_data_mode;
		u8 load_aisp_cert_mode = g_lua_iq_config.iq_cfg[chan_id].load_aisp_cert_data_mode;
		u8 load_aisp_config_mode = g_lua_iq_config.iq_cfg[chan_id].load_aisp_config_mode;
		u8 load_cc_3d_mode=g_lua_iq_config.iq_cfg[chan_id].load_cc_3d_data_mode;
		u8 load_vignette_cali_mode=g_lua_iq_config.iq_cfg[chan_id].load_vignette_cali_load_mode;
		p_file_data = &p_flow_chan_pkg->file_data[file_id];
		p_file_data->chan_id = chan_id;
		p_file_data->file_type_id = file_id;
		get_file_type_name(file_id,name.file_type_char,sizeof(name.file_type_char));

		switch(file_id){
			case FILE_ADJ:
				memcpy(p_file_data->filename,g_lua_iq_config.iq_cfg[chan_id].adj_path,sizeof(p_file_data->filename));
				if(prepare_def_adj_bin(p_flow_chan_pkg,load_adj_mode,&name, p_file_data->filename,
					sizeof(p_file_data->filename))<0){
					return -1;
				}
				if(p_flow_chan_pkg->img_cfg.flow_ctrl_info.fusion_work_mode==1){

				}
				break;
			case FILE_AEB:
				memcpy(p_file_data->filename,g_lua_iq_config.iq_cfg[chan_id].aeb_path,sizeof(p_file_data->filename));
				if(prepare_def_aeb_bin(p_flow_chan_pkg,load_aeb_mode,&name, p_file_data->filename,
					sizeof(p_file_data->filename))<0){
					return -1;
				}
				break;
			case FILE_LEN:
				/*fix me*/;
				break;
			case FILE_CC_REG:
				/* fix me */
				break;
			case FILE_CC_3D_0:
			case FILE_CC_3D_1:
			case FILE_CC_3D_2:
			case FILE_CC_3D_3:
				memcpy(p_file_data->filename, g_lua_iq_config.iq_cfg[chan_id].cc_3d_path[file_id], sizeof(p_file_data->filename));
				if(prepare_def_cc_3d_bin(p_flow_chan_pkg, load_cc_3d_mode, &name, p_file_data->filename,
					sizeof(p_file_data->filename), file_id) < 0){
					return -1;
				}
				break;
			case FILE_CALI:
				prepare_def_cali_bin();
				break;
			case FILE_VIGNETTE_LOW:
				memcpy(p_file_data->filename, g_lua_iq_config.iq_cfg[chan_id].vignette_cali_low_ct_path, sizeof(p_file_data->filename));
				if(prepare_def_vignette_cali_bin(p_flow_chan_pkg, load_vignette_cali_mode, chan_id, p_file_data->filename,
					sizeof(p_file_data->filename), file_id) < 0){
					return -1;
				}
				break;
			case FILE_VIGNETTE_HIGH:
				memcpy(p_file_data->filename, g_lua_iq_config.iq_cfg[chan_id].vignette_cali_high_ct_path, sizeof(p_file_data->filename));
				if(prepare_def_vignette_cali_bin(p_flow_chan_pkg, load_vignette_cali_mode, chan_id, p_file_data->filename,
					sizeof(p_file_data->filename), file_id) < 0){
					return -1;
				}
				break;
			case FILE_AISP_NN:
				memcpy(p_file_data->filename, g_lua_iq_config.iq_cfg[chan_id].aisp_nn_path, sizeof(p_file_data->filename));
				if(prepare_aisp_nn_bin(&name,p_flow_chan_pkg, load_aisp_mode,p_file_data->filename, IF_FILE_NAME_SIZE)<0){
					return -1;
				}
				break;
			case FILE_AISP_KEY:
				memcpy(p_file_data->filename, g_lua_iq_config.iq_cfg[chan_id].aisp_key_path, sizeof(p_file_data->filename));
				if(prepare_aisp_key_bin(p_flow_chan_pkg, load_aisp_key_mode,p_file_data->filename, IF_FILE_NAME_SIZE)<0){
					return -1;
				}
				break;
			case FILE_AISP_DIGEST:
				memcpy(p_file_data->filename, g_lua_iq_config.iq_cfg[chan_id].aisp_digest_path, sizeof(p_file_data->filename));
				if(prepare_aisp_digest_bin(p_flow_chan_pkg, load_aisp_digest_mode,p_file_data->filename,IF_FILE_NAME_SIZE)<0){
					return -1;
				}
				break;
			case FILE_AISP_CONFIG:
				memcpy(p_file_data->filename, g_lua_iq_config.iq_cfg[chan_id].aisp_config_path, sizeof(p_file_data->filename));
				if (prepare_aisp_config_lua(&name, p_flow_chan_pkg, load_aisp_config_mode,p_file_data->filename,IF_FILE_NAME_SIZE)<0){
					return -1;
				}
				break;
			case FILE_AISP_CERT:
				memcpy(p_file_data->filename, g_lua_iq_config.iq_cfg[chan_id].aisp_cert_path, sizeof(p_file_data->filename));
				if(prepare_aisp_cert_bin(p_flow_chan_pkg, load_aisp_cert_mode,p_file_data->filename,IF_FILE_NAME_SIZE)<0){
					return -1;
				}
				break;

			default:
				break;
		}
	}
	return 0;
}

int collect_def_param_binfile(img_gen_info_t *p_img_flow_info)
{
	u8 chan_id = 0;
	img_gen_chan_pkg_t *p_chan_pkg = NULL;
	memset(&g_lua_iq_config,0,sizeof(lua_iq_config_t));
	if(load_iq_config_lua(p_img_flow_info,&g_lua_iq_config)<0){
		return -1;
	}

	for (chan_id = 0; chan_id < p_img_flow_info->chan_num; chan_id++) {
		p_chan_pkg = &p_img_flow_info->flow_chan_pkg[chan_id];
		if(get_binfile_name(p_chan_pkg,chan_id)<0){
			return -1;
		}
	}

	return 0;
}

#if 0
static int do_lens_shading_calibration(const char* shading_file, int chan_index, u32 vig_enable, uint16 ratio)
{
	if(shading_file == NULL){
		IFA_ERROR("The input of do_lens_shading_compensation has NULL pointer!\n");
	}
	int fd_lenshading = -1;
	ik_vignette_t vignette_info = {0};
	img_calib_vig_correction_info_t load_vig;
	memset(&load_vig, 0, sizeof(load_vig));
	ik_calib_vignette_info_t trans_vig;
	memset(&trans_vig, 0, sizeof(trans_vig));
	if(vig_enable){
		if((fd_lenshading = open(shading_file, O_RDONLY, 0)) < 0) {
			printf("lens_shading.bin cannot be opened\n");
		    return -1;
		}
	   	if(read(fd_lenshading, &load_vig, sizeof(load_vig)) != sizeof(load_vig)) {
		 	printf("read calib_vignette_info error\n");
			close(fd_lenshading);
		    return -1;
		}
		close(fd_lenshading);
		vignette_info.calib_mode_enable = 0; //when set calib_mode_enable to 0, not use current_vin_sensor_geo
		if (img_vig_transform_to_ik_format(&load_vig.calib_vig_info, &trans_vig) < 0) {
			printf("img_vig_transform_to_ik_format error!\n");
			return -1;
		}

		int ret_r, ret_gr, ret_b, ret_gb;
		ret_r = img_vig_compensation_ratio_adjust(trans_vig.vig_gain_tbl_R,ratio);
		ret_gr = img_vig_compensation_ratio_adjust(trans_vig.vig_gain_tbl_Gr, ratio);
		ret_b = img_vig_compensation_ratio_adjust(trans_vig.vig_gain_tbl_B, ratio);
		ret_gb = img_vig_compensation_ratio_adjust(trans_vig.vig_gain_tbl_Gb, ratio);
		if(ret_r<0||ret_gr<0||ret_b<0||ret_gb<0)
		{
			printf("img_vig_compensation_ratio_adjust failed\n");
			return -1;
		}
	}
	memset(&vignette_info.vin_sensor_geo, 0, sizeof(ik_vin_sensor_geometry_t));
	memcpy(&vignette_info.calib_vignette_info, &trans_vig, sizeof(ik_calib_vignette_info_t));

	ik_set_vignette_enb(chan_index, vig_enable);
    ik_set_vignette(chan_index, &vignette_info);

	if(vig_enable){
		printf("Channel[%d] Verify Lens Shading Done, Check whether shading in corners disappear\n",chan_index);
	}

	return 0;
}
#endif

void feed_ca_info(ik_cawarp_info_t* ca_info, calib_cawarp_info_t* load_ca)
{
	ca_info->ver_grid_num = load_ca->ver_grid_num;
	ca_info->hor_grid_num = load_ca->hor_grid_num;
	ca_info->tile_height_exp = load_ca->tile_height_exp;
	ca_info->tile_width_exp = load_ca->tile_width_exp;
	ca_info->enb_2_stage_compensation = load_ca->enb_2_stage_compensation;
	memcpy(&ca_info->vin_sensor_geo, &load_ca->vin_sensor_geo, sizeof(ik_vin_sensor_geometry_t));
	memcpy(ca_info->p_cawarp_red, load_ca->p_cawarp_red, sizeof(ik_grid_point_t)*MAX_NUM_CAWARP_TABLE);
	memcpy(ca_info->p_cawarp_blue, load_ca->p_cawarp_blue, sizeof(ik_grid_point_t)*MAX_NUM_CAWARP_TABLE);

	return;
}

static int do_chromatic_aberration_calibration(const char* ca_file, int chan_index, u32 ca_enable, u16 ratio)
{
	if(ca_file == NULL){
		IFA_ERROR("The input of do_chromatic_aberration_compensation has NULL pointer!\n");
	}
	int fd_ca = -1;
	int rval = 0;
	calib_cawarp_info_t load_ca;
	ik_cawarp_info_t ca_info = {0};
	memset(&load_ca, 0, sizeof(load_ca));

	ik_set_cawarp_enb(chan_index, ca_enable);
	if(ca_enable){
		if((fd_ca = open(ca_file, O_RDONLY, 0)) < 0) {
			printf("ca.bin cannot be opened\n");
			rval = -1;
		    return rval;
		}
		if(read(fd_ca, &load_ca, sizeof(load_ca)) != sizeof(load_ca)) {
			printf("read calib_ca_info error\n");
			close(fd_ca);
			fd_ca =-1;
			rval = -1;
		    return rval;
		}
		close(fd_ca);
		fd_ca = -1;
	}

	if(ca_enable){
		ca_info.p_cawarp_red = (ik_grid_point_t *) malloc(sizeof(ik_grid_point_t)*MAX_NUM_CAWARP_TABLE);
		if(ca_info.p_cawarp_red == NULL){
			printf("Not enough memory for ca_info red table buffer!\n");
			rval = -1;
			goto do_chromatic_aberration_calibration_exit;
		}
		ca_info.p_cawarp_blue = (ik_grid_point_t *) malloc(sizeof(ik_grid_point_t)*MAX_NUM_CAWARP_TABLE);
		if(ca_info.p_cawarp_blue == NULL){
			printf("Not enough memory for ca_info blue table buffer!\n");
			rval = -1;
			goto do_chromatic_aberration_calibration_exit;
		}
		if(img_ca_compensation_ratio_adjust(load_ca.p_cawarp_red, load_ca.ver_grid_num, load_ca.hor_grid_num, ratio) < 0){
			printf("img_ca_compensation_ratio_adjust cawarp_red failed\n");
			rval = -1;
			goto do_chromatic_aberration_calibration_exit;
		}
		if(img_ca_compensation_ratio_adjust(load_ca.p_cawarp_blue, load_ca.ver_grid_num, load_ca.hor_grid_num, ratio) < 0){
			printf("img_ca_compensation_ratio_adjust cawarp_blue failed\n");
			rval = -1;
			goto do_chromatic_aberration_calibration_exit;
		}
		feed_ca_info(&ca_info, &load_ca);
		ca_info.version = 538444801;
		ik_set_cawarp_info(chan_index, &ca_info);
		printf("Channel[%d] Verify CA Done, Check whether chromatic aberration disappear\n",chan_index);
		goto do_chromatic_aberration_calibration_exit;
	}

	return rval;

do_chromatic_aberration_calibration_exit:
	if(ca_info.p_cawarp_red){
		free(ca_info.p_cawarp_red);
		ca_info.p_cawarp_red = NULL;
	}
	if(ca_info.p_cawarp_blue){
		free(ca_info.p_cawarp_blue);
		ca_info.p_cawarp_blue = NULL;
	}
	return rval;
}

static int do_bad_pixel_calibration(const char* bpc_file,u8 *fpn_map_addr,u32 fpn_map_size,u32 width,u32 height,uint32 chan_index,u32 sbp_enable)
{
	u32 raw_pitch = ROUND_UP(width/8, 32);
	int fd_bpc = -1;
	ik_set_static_bad_pxl_corr_enb(chan_index, sbp_enable);
	if(sbp_enable){
		if((fd_bpc = open(bpc_file, O_RDONLY, 0)) < 0) {
			printf("bpc_map_bin cannot be opened\n");
			return -1;
		}
		if(read(fd_bpc, fpn_map_addr, fpn_map_size) != fpn_map_size) {
			printf("read bpc_map_bin error\n");
			close(fd_bpc);
			return -1;
		}
		close(fd_bpc);

		ik_static_bad_pixel_correction_internal_t sbp_corr_itnl;
		sbp_corr_itnl.enable = 3;
		sbp_corr_itnl.pixel_map_width = width;
		sbp_corr_itnl.pixel_map_height = height;
		sbp_corr_itnl.pixel_map_pitch = raw_pitch;
		sbp_corr_itnl.p_map = fpn_map_addr;

		ik_set_static_bad_pxl_corr_itnl(chan_index, &sbp_corr_itnl);
	}

	if(sbp_enable){
		printf("Channel[%d] Verify Bad Pixel Calibration Done\n",chan_index);
	}

	return 0;
}
static int apply_awb_calibration(img_calib_awb_info_t *load_awb_low_ct, img_calib_awb_info_t *load_awb_high_ct, int chan_index)
{
	u32 update_channel = 0;
	update_channel |= (1<<chan_index);

	wb_gain_t low_ct_gain, high_ct_gain;
	u32 low_red_target, low_green_target, low_blue_target;
	u32 high_red_target, high_green_target, high_blue_target;

	low_ct_gain.r_gain = load_awb_low_ct->calib_awb_info.org_wb_r;
	low_ct_gain.b_gain = load_awb_low_ct->calib_awb_info.org_wb_b;
	low_ct_gain.g_gain = 1024;
	low_red_target = load_awb_low_ct->calib_awb_info.ref_wb_r;//golden data
	low_blue_target = load_awb_low_ct->calib_awb_info.ref_wb_b;
	low_green_target = 1024;

	high_ct_gain.r_gain = load_awb_high_ct->calib_awb_info.org_wb_r;
	high_ct_gain.b_gain = load_awb_high_ct->calib_awb_info.org_wb_b;
	high_ct_gain.g_gain = 1024;
	high_red_target = load_awb_high_ct->calib_awb_info.ref_wb_r;
	high_blue_target = load_awb_high_ct->calib_awb_info.ref_wb_b;
	high_green_target = 1024;

	int low_r, low_b, high_r, high_b;
	awb_cali_info_t awb_cali_info;
	memset(&awb_cali_info, 0, sizeof(awb_cali_info_t));
	//Threshold
	low_r = low_red_target - low_ct_gain.r_gain;
	low_r = ABS(low_r);
	high_r = high_red_target - high_ct_gain.r_gain;
	high_r = ABS(high_r);
	low_b = low_blue_target - low_ct_gain.b_gain;
	low_b = ABS(low_b);
	high_b = high_blue_target - high_ct_gain.b_gain;
	high_b = ABS(high_b);
	awb_cali_info.awb_cali_thre_r = (u16) MAX(low_r, high_r);
	awb_cali_info.awb_cali_thre_b = (u16) MAX(low_b, high_b);
	//low CT
	awb_cali_info.awb_cali_shift_org_gain[0].r_gain = low_ct_gain.r_gain;
	awb_cali_info.awb_cali_shift_org_gain[0].g_gain = low_ct_gain.g_gain;
	awb_cali_info.awb_cali_shift_org_gain[0].b_gain = low_ct_gain.b_gain;
	awb_cali_info.awb_cali_shift_ref_gain[0].r_gain = low_red_target;
	awb_cali_info.awb_cali_shift_ref_gain[0].g_gain = low_green_target;
	awb_cali_info.awb_cali_shift_ref_gain[0].b_gain = low_blue_target;
	//high CT
	awb_cali_info.awb_cali_shift_org_gain[1].r_gain = high_ct_gain.r_gain;
	awb_cali_info.awb_cali_shift_org_gain[1].g_gain = high_ct_gain.g_gain;
	awb_cali_info.awb_cali_shift_org_gain[1].b_gain = high_ct_gain.b_gain;
	awb_cali_info.awb_cali_shift_ref_gain[1].r_gain = high_red_target;
	awb_cali_info.awb_cali_shift_ref_gain[1].g_gain = high_green_target;
	awb_cali_info.awb_cali_shift_ref_gain[1].b_gain = high_blue_target;

	awb_config_t p_awb_cfg;
	awb_config_dump(&p_awb_cfg,chan_index);
	memcpy(&p_awb_cfg.api_awb_stuff.awb_cali_info,&awb_cali_info,sizeof(awb_cali_info_t));
	main_load_aeb_pre_config(chan_index,NULL,&p_awb_cfg,NULL);

	return 0;
}

static int do_awb_calibration(const char* awb_low_ct_file, const char* awb_high_ct_file, int chan_index, u32 awb_enable)
{
	int reval = 0;
	int fd_awb = -1;;

	img_calib_awb_info_t load_awb_low_ct;
	img_calib_awb_info_t load_awb_high_ct;
	memset(&load_awb_low_ct, 0, sizeof(load_awb_low_ct));
	memset(&load_awb_high_ct, 0, sizeof(load_awb_high_ct));

	if(awb_enable){
		if((fd_awb = open(awb_low_ct_file, O_RDONLY, 0)) < 0){
			IFA_ERROR("awb_low_ct_file cannot be opened\n");
			return -1;
		}
		if(read(fd_awb, &load_awb_low_ct, sizeof(load_awb_low_ct)) != sizeof(load_awb_low_ct)){
			IFA_ERROR("read calib awb correction(low_ct)\n");
			close(fd_awb);
			return -1;
		}
		close(fd_awb);
		if((fd_awb = open(awb_high_ct_file, O_RDONLY, 0)) < 0){
			IFA_ERROR("awb_high_ct_file cannot be opened\n");
			return -1;
		}
		if(read(fd_awb, &load_awb_high_ct, sizeof(load_awb_high_ct)) != sizeof(load_awb_high_ct)){
			IFA_ERROR("read calib awb correction(high_ct)\n");
			close(fd_awb);
			return -1;
		}
		close(fd_awb);

		apply_awb_calibration(&load_awb_low_ct, &load_awb_high_ct, chan_index);
		IFA_INFO("Verify AWB Calibration Shift Done\n");
	}

	return reval;
}

static int load_calibration_config(img_gen_info_t *p_img_flow_info)
{
	char low_ct_filename[IF_FILE_NAME_SIZE] = {0};
	char high_ct_filename[IF_FILE_NAME_SIZE] = {0};
	// char lens_shading_filename[IF_FILE_NAME_SIZE] = {0};
	char bpc_filename[IF_FILE_NAME_SIZE] = {0};
	char ca_filename[IF_FILE_NAME_SIZE] = {0};
	int index;
	u32 vin_width = 0;
	u32 vin_height = 0;
	uint16 ratio = 0;
	u32 fpn_buf_length = 0;
	uintptr_t fpn_start_addr = 0;
	u8 *fpn_map_addr = 0;

	u32 awb_enable = 0;
	// u32 vig_enable = 0;
	u32 sbp_enable = 0;
	u32 ca_enable = 0;

	for(index = 0; index < p_img_flow_info->chan_num; index++){
		if(p_img_flow_info->flow_chan_pkg[index].img_cfg.img_vin_type == YUV_INPUT){
			continue;
		}
		vin_width = p_img_flow_info->flow_chan_pkg[index].img_cfg.raw_width;
		vin_height = p_img_flow_info->flow_chan_pkg[index].img_cfg.raw_height;

		//do awb calibration
		if(g_lua_iq_config.iq_cfg[index].load_awb_cali_load_mode == 1){
			snprintf(low_ct_filename,sizeof(low_ct_filename), "%s/vin%d_low_ct_cali_awb.bin",
				CALIB_DATA_PATH, index);
			snprintf(high_ct_filename,sizeof(high_ct_filename), "%s/vin%d_high_ct_cali_awb.bin",
				CALIB_DATA_PATH, index);
			awb_enable=1;
		}else if(g_lua_iq_config.iq_cfg[index].load_awb_cali_load_mode == 2){
			memcpy(low_ct_filename, g_lua_iq_config.iq_cfg[index].awb_cali_low_ct_path, IF_FILE_NAME_SIZE);
			memcpy(high_ct_filename, g_lua_iq_config.iq_cfg[index].awb_cali_high_ct_path, IF_FILE_NAME_SIZE);
			awb_enable=1;
		}else{
			awb_enable=0;
		}
		if(do_awb_calibration(low_ct_filename, high_ct_filename, index, awb_enable)<0){
			IFA_ERROR("do_awb_compensation\n");
			return -1;
		}

		//do lens_shading calibration
		// if(g_lua_iq_config.iq_cfg[index].load_vignette_cali_load_mode == 1){
		// 	snprintf(lens_shading_filename, sizeof(lens_shading_filename),"%s/vin%d_%ux%u_cali_lens_shading.bin",
		// 		CALIB_DATA_PATH, index, vin_width, vin_height);
		// 	vig_enable=1;
		// }else if(g_lua_iq_config.iq_cfg[index].load_vignette_cali_load_mode == 2){
		// 	memcpy(lens_shading_filename, g_lua_iq_config.iq_cfg[index].vignette_cali_path, IF_FILE_NAME_SIZE);
		// 	vig_enable=1;
		// }else{
		// 	vig_enable=0;
		// }
		// ratio = g_lua_iq_config.iq_cfg[index].vignette_cali_compensation_ratio;
		// if(do_lens_shading_calibration(lens_shading_filename, index, vig_enable, ratio)<0){
		// 	IFA_ERROR("do_lens_shading_compensation. The filename is %s.\n", lens_shading_filename);
		// 	return -1;
		// }

		//do bpc calibration
		if(g_lua_iq_config.iq_cfg[index].load_bpc_cali_load_mode == 1){
			snprintf(bpc_filename, sizeof(bpc_filename),"%s/vin%d_%ux%u_bright_bad_pixel.bin",
				CALIB_DATA_PATH, index, vin_width, vin_height);
			sbp_enable=1;
		}else if(g_lua_iq_config.iq_cfg[index].load_bpc_cali_load_mode == 2){
			memcpy(bpc_filename, g_lua_iq_config.iq_cfg[index].bpc_cali_path, IF_FILE_NAME_SIZE);
			sbp_enable=1;
		}else{
			sbp_enable=0;
		}
		if(sbp_enable){
			img_get_sbp_map_buf(&fpn_start_addr, &fpn_buf_length, index);
			if(!fpn_start_addr || !fpn_buf_length) {
				IFA_ERROR("get_sbp_buf failed\n");
				return -1;
			}
			fpn_map_addr = (u8 *)fpn_start_addr;
			memset(fpn_map_addr, 0, fpn_buf_length);
		}
		if(do_bad_pixel_calibration(bpc_filename, fpn_map_addr, fpn_buf_length,
			vin_width, vin_height, (uint32)index, sbp_enable) < 0){
			IFA_ERROR("do_bad_pixel_calibration. The filename is %s.\n", bpc_filename);
			return -1;
		}

		//do ca calibration
		if(g_lua_iq_config.iq_cfg[index].load_ca_cali_load_mode == 1){
			snprintf(ca_filename, sizeof(ca_filename), "%s/vin%d_cali_ca.bin", CALIB_DATA_PATH, index);
			ca_enable=1;
		}else if(g_lua_iq_config.iq_cfg[index].load_ca_cali_load_mode == 2){
			memcpy(ca_filename, g_lua_iq_config.iq_cfg[index].ca_cali_path, IF_FILE_NAME_SIZE);
			ca_enable=1;
		}else{
			ca_enable=0;
		}
		ratio = g_lua_iq_config.iq_cfg[index].ca_cali_compensation_ratio;
		if(do_chromatic_aberration_calibration(ca_filename, index, ca_enable, ratio)<0){
			IFA_ERROR("do_ca_compensation. The filename is %s.\n", ca_filename);
			return -1;
		}
	}

	return 0;
}

static int open_vig_bin(img_gen_chan_pkg_t *p_chan_info, img_calib_vig_correction_info_t* vig_bin)
{
	int fd_lenshading = -1;
	char filename[IF_FILE_NAME_SIZE]={0};
	memset(vig_bin, 0, MAX_VIG_BIN_NUM * sizeof(img_calib_vig_correction_info_t));

	snprintf(filename, sizeof(p_chan_info->file_data[0].filename), "%s", p_chan_info->file_data[FILE_VIGNETTE_LOW].filename);
	if(access(filename, 0) < 0){
		IFA_ERROR("Can't find vignette calibration low cct binary file:%s\n", filename);
		return -1;
	}
	if((fd_lenshading = open(filename, O_RDONLY, 0)) < 0){
		IFA_ERROR("low cct lens_shading.bin cannot be opened\n");
		return -1;
	}
	if(read(fd_lenshading, &vig_bin[VIG_LOW_IDX], sizeof(img_calib_vig_correction_info_t)) != sizeof(img_calib_vig_correction_info_t)){
		IFA_ERROR("read low cct calib_vignette_info error\n");
		close(fd_lenshading);
		return -1;
	}
	close(fd_lenshading);

	snprintf(filename, sizeof(p_chan_info->file_data[0].filename), "%s", p_chan_info->file_data[FILE_VIGNETTE_HIGH].filename);
	if(access(filename, 0) < 0){
		IFA_ERROR("Can't find vignette calibration high cct binary file:%s\n", filename);
		return -1;
	}
	if((fd_lenshading = open(filename, O_RDONLY, 0)) < 0){
		IFA_ERROR("high cct lens_shading.bin cannot be opened\n");
		return -1;
	}
	if(read(fd_lenshading, &vig_bin[VIG_HIGH_IDX], sizeof(img_calib_vig_correction_info_t)) != sizeof(img_calib_vig_correction_info_t)){
		IFA_ERROR("read high cct calib_vignette_info error\n");
		close(fd_lenshading);
		return -1;
	}
	close(fd_lenshading);

	return 0;
}

int load_vignette_cali_bin(img_gen_info_t *p_img_flow_info)
{
	int rval = 0;
	u8 chan_id;
	vig_binary_addr_t vig_addr[CONFIG_AMBARELLA_MAX_CHANNEL_NUM];
	img_calib_vig_correction_info_t vig_bin[CONFIG_AMBARELLA_MAX_CHANNEL_NUM][MAX_VIG_BIN_NUM];
	img_gen_chan_pkg_t *p_chan_info = NULL;

	do {
		if(p_img_flow_info == NULL){
			IFA_ERROR("the input parameter is NULL pointer\n");
			rval = -1;
			break;
		}
		for(chan_id = 0; chan_id < p_img_flow_info->chan_num; chan_id++){
			if(g_lua_iq_config.iq_cfg[chan_id].load_vignette_cali_load_mode == 0){
				vig_addr[chan_id].enable = 0;
				vig_addr[chan_id].vig_cali_low = NULL;
				vig_addr[chan_id].vig_cali_high = NULL;
			}else{
				vig_addr[chan_id].enable = 1;
				p_chan_info = &p_img_flow_info->flow_chan_pkg[chan_id];
				if(open_vig_bin(p_chan_info, vig_bin[chan_id]) < 0){
					IFA_ERROR("open_vig_bin\n");
					rval = -1;
					break;
				}
				vig_addr[chan_id].vig_cali_low = &vig_bin[chan_id][VIG_LOW_IDX];
				vig_addr[chan_id].vig_cali_high = &vig_bin[chan_id][VIG_HIGH_IDX];
			}
		}
	}while(0);

	if(rval == 0){
		if(img_adj_load_vignette_binary(vig_addr)<0){
			IFA_ERROR("img_adj_load_vignette_binary failed\n");
			rval= -1;
		}
	}

	return rval;
}

static int preload_config_fastboot(int fd,aaa_output_t *p_aaa_output,
	api_adj_stuff_t *p_adj_cfg,ae_config_t *p_ae_cfg, u8 chan_id)
{
	fd = fd;
	p_aaa_output = p_aaa_output;
	p_adj_cfg = p_adj_cfg;
	p_ae_cfg = p_ae_cfg;
	chan_id = chan_id;
	#if 0
	u32 dsp_size = 0;
	u8 *fb_mem = NULL;

	ik_wb_gain_t preload_wb_gain = {0};
	struct iav_fb_hdr *fb_hdr = NULL;
	struct iav_querymem query_mem;
	struct iav_mem_part_info *mem_part = NULL;
	struct iav_mem_info *mem = NULL;

	query_mem.mid = IAV_MEM_PARTITION;
	mem_part = &query_mem.arg.partition;
	mem_part->pid= IAV_PART_FB_DATA;
	if (ioctl(fd, IAV_IOC_QUERY_MEMBLOCK, &query_mem) < 0) {
		perror("IAV_IOC_QUERY_MEMBLOCK");
		return -1;
	}

	mem = &mem_part->mem;
	dsp_size = mem->length;
	if (!dsp_size) {
		return -1;
	}

	fb_mem = mmap(NULL, dsp_size, PROT_READ, MAP_SHARED, fd, mem->addr);
	if (fb_mem == MAP_FAILED) {
		perror("mmap (%d) failed: %s\n");
		return -1;
	}

	if (fb_mem) {
		fb_hdr = (struct iav_fb_hdr *)fb_mem;
		preload_wb_gain.gain_r = fb_hdr->pre_aeb[chan_id].r_gain;
		preload_wb_gain.gain_b = fb_hdr->pre_aeb[chan_id].b_gain;
		p_aaa_output->ae_output[0].dgain = fb_hdr->pre_aeb[chan_id].d_gain;
 		p_aaa_output->ae_output[0].shutter_index = fb_hdr->pre_aeb[chan_id].shutter_row;
		p_aaa_output->ae_output[1].shutter_index = fb_hdr->pre_aeb[chan_id].shutter_row_short;
		p_aaa_output->ae_output[0].agc_index = fb_hdr->pre_aeb[chan_id].agc_index;
		p_aaa_output->extra_gain = fb_hdr->pre_aeb[chan_id].extra_gain;
		p_adj_cfg->bw_mode = fb_hdr->night_mode;
		if((fb_hdr->auto_knee[chan_id]>>8) & 0x01){
			p_ae_cfg->api_ae_stuff.ae_auto_knee = (fb_hdr->auto_knee[chan_id] & 0x00FF);
		}
		p_aaa_output->ae_output[0].iris_index = 0;//hard code to default value, fix me

		printf("Preload AWB in memory: r_gain=%d, b_gain=%d\n",preload_wb_gain.gain_r, preload_wb_gain.gain_b);
		printf("Preload AE in memory: d_gain=%d, shutter_row=%d, agc_index=%d,shutter_row_short=%d,ae_auto_knee=%d\n",\
			p_aaa_output->ae_output[0].dgain,p_aaa_output->ae_output[0].shutter_index,\
			p_aaa_output->ae_output[0].agc_index,p_aaa_output->ae_output[1].shutter_index, \
			p_ae_cfg->api_ae_stuff.ae_auto_knee,p_aaa_output->extra_gain);

		p_aaa_output->awb_output.video_wb_gain.r_gain = preload_wb_gain.gain_r >> 2;
		p_aaa_output->awb_output.video_wb_gain.b_gain = preload_wb_gain.gain_b >> 2;
		p_aaa_output->awb_output.video_wb_gain.g_gain = AWB_UNIT_GAIN;

		p_aaa_output->awb_output.shutter_ratio[0]=p_aaa_output->ae_output[1].shutter_index==0?16:
			(float)p_aaa_output->ae_output[0].shutter_index*HDR_EXPOSURE_RATIO_UNIT/p_aaa_output->ae_output[1].shutter_index;
		printf("fastboot shutter ratio=%d\n",p_aaa_output->awb_output.shutter_ratio[0]);
	}

	if (fb_mem) {
		munmap(fb_mem, dsp_size);
		fb_mem = NULL;
	}
#endif
	return 0;
}

static int load_aaa_config(img_gen_info_t *p_img_flow_info, lua_iq_config_t* p_lua_cfg, u8 boot_mode)
{
	u32 chan_index = 0;
	int rval = 0;
	u32 vin_chan_num = p_img_flow_info->chan_num;
	int fd = p_img_flow_info->fd_iav;
	int fd_aaa_param = -1;
	u8 use_amba_default_aaa_flag = 0;
	u8 preload_flag = 0;
	img_gen_ae_line_param aeb_ae_line_param;

	do{
		if(boot_mode == SYSTEM_FAST_BOOT){
			preload_flag = 1;
		}else if(p_lua_cfg->preload_enable && access(AAA_BINARY_PATH,0) == 0){
			preload_flag = 1;
			if((fd_aaa_param = open(AAA_BINARY_PATH, O_RDONLY, 0)) < 0) {
				IFA_ERROR("aaa param.bin cannot be opened\n");
				rval = -1;
				break;
			}
		}
		for(chan_index = 0; chan_index < vin_chan_num; chan_index++){
			awb_config_t p_awb_cfg;
			ae_config_t p_ae_cfg;
			api_adj_stuff_t p_adj_cfg;
			aaa_output_t pre_aaa_output;
			use_amba_default_aaa_flag = p_lua_cfg->iq_cfg[chan_index].use_amba_default_aaa_cfg;
			if(use_amba_default_aaa_flag){
				awb_config_dump(&p_awb_cfg, chan_index);
				ae_config_dump(&p_ae_cfg, chan_index);
				adj_api_config_dump(&p_adj_cfg, chan_index);
			}else{
				memcpy(&p_awb_cfg, &p_lua_cfg->iq_cfg[chan_index].lua_awb_cfg, sizeof(awb_config_t));
				memcpy(&p_ae_cfg, &p_lua_cfg->iq_cfg[chan_index].lua_ae_cfg, sizeof(ae_config_t));
				memcpy(&p_adj_cfg, &p_lua_cfg->iq_cfg[chan_index].lua_adj_stuff, sizeof(api_adj_stuff_t));
				if(preload_flag){
					if(boot_mode == SYSTEM_FAST_BOOT){//fastboot preload
						IFA_INFO("into fastboot\n");
						if(preload_config_fastboot(fd, &pre_aaa_output, &p_adj_cfg, &p_ae_cfg, chan_index)<0){
							IFA_ERROR("preload_config_fastboot error\n");
							rval = -1;
							break;
						}
					}else{//preconfig
						IFA_INFO("into preconfig\n");
						if(read(fd_aaa_param, &p_awb_cfg, sizeof(awb_config_t)) != sizeof(awb_config_t)) {
							IFA_ERROR("read aaa_param error\n");
							close(fd_aaa_param);
							fd_aaa_param = -1;
							rval = -1;
							break;
						}
						if(read(fd_aaa_param, &p_ae_cfg, sizeof(ae_config_t)) != sizeof(ae_config_t)) {
							IFA_ERROR("read aaa_param error\n");
							close(fd_aaa_param);
							fd_aaa_param = -1;
							rval = -1;
							break;
						}
						if(read(fd_aaa_param, &p_adj_cfg, sizeof(api_adj_stuff_t)) != sizeof(api_adj_stuff_t)) {
							IFA_ERROR("read aaa_param error\n");
							close(fd_aaa_param);
							fd_aaa_param = -1;
							rval = -1;
							break;
						}
						if(read(fd_aaa_param, &pre_aaa_output, sizeof(aaa_output_t)) != sizeof(aaa_output_t)) {
							IFA_ERROR("read aaa_param error\n");
							close(fd_aaa_param);
							fd_aaa_param = -1;
							rval = -1;
							break;
						}
					}
					p_awb_cfg.awb_pre_init_point.r_gain = pre_aaa_output.awb_output.video_wb_gain.r_gain;
					p_awb_cfg.awb_pre_init_point.g_gain = pre_aaa_output.awb_output.video_wb_gain.g_gain;
					p_awb_cfg.awb_pre_init_point.b_gain = pre_aaa_output.awb_output.video_wb_gain.b_gain;
					p_awb_cfg.awb_pre_ratio = pre_aaa_output.awb_output.shutter_ratio[0];
					p_ae_cfg.pre_init_shutter_row = pre_aaa_output.ae_output[0].shutter_index;
					p_ae_cfg.pre_init_agc_index = pre_aaa_output.ae_output[0].agc_index;
					p_ae_cfg.pre_init_dgain = pre_aaa_output.ae_output[0].dgain;
					p_ae_cfg.pre_init_iris_index = pre_aaa_output.ae_output[0].iris_index;
					p_ae_cfg.pre_extra_gain = pre_aaa_output.extra_gain ? pre_aaa_output.extra_gain: 1024;
					IFA_INFO("awb_pre_init_point =%d,%d,%d\n", p_awb_cfg.awb_pre_init_point.r_gain,
						p_awb_cfg.awb_pre_init_point.g_gain, p_awb_cfg.awb_pre_init_point.b_gain);
					IFA_INFO("awb_pre_ratio =%d\n", p_awb_cfg.awb_pre_ratio);
					IFA_INFO("pre_init_dgain =%d\n", p_ae_cfg.pre_init_dgain);
					IFA_INFO("pre_init_agc_index =%d\n", p_ae_cfg.pre_init_agc_index);
					IFA_INFO("pre_init_shutter_row =%d\n", p_ae_cfg.pre_init_shutter_row);
					IFA_INFO("pre_init_iris_index =%d\n", p_ae_cfg.pre_init_iris_index);
					IFA_INFO("pre_extra_gain =%d\n", p_ae_cfg.pre_extra_gain);
				}
			}
			if(p_img_flow_info->flow_chan_pkg[chan_index].img_cfg.img_vin_type == SENSOR_INPUT_MONO){
				p_awb_cfg.api_awb_stuff.awb_enable = 0;//no awb for MONO
				p_awb_cfg.awb_pre_init_point.r_gain = 1024;
				p_awb_cfg.awb_pre_init_point.g_gain = 1024;
				p_awb_cfg.awb_pre_init_point.b_gain = 1024;
				p_awb_cfg.awb_pre_ratio = 1;
			}
			main_load_aeb_pre_config(chan_index, &p_ae_cfg, &p_awb_cfg, &p_adj_cfg);

			if(get_current_ae_line_param(&aeb_ae_line_param, chan_index) < 0){
				IFA_ERROR("get_current_ae_line_param\n");
				return -1;
			}
			aeb_ae_line_param.anti_flicker_mode = IF_NO_ANTI_FLICKER;
			aeb_ae_line_param.slow_shutter_enable = p_lua_cfg->iq_cfg[chan_index].slow_shutter_ctrl;
			if(set_current_ae_line_param(&aeb_ae_line_param, chan_index) < 0){
				IFA_ERROR("set_current_ae_line_param\n");
				return -1;
			}
			if(set_aeb_ae_line_param(&aeb_ae_line_param, chan_index) < 0){
				IFA_ERROR("set_current_ae_line_param\n");
				return -1;
			}
		}
	}while(0);
	if(fd_aaa_param >= 0){
		close(fd_aaa_param);
		fd_aaa_param = -1;
	}

	return rval;
}

static int load_lens_params(img_gen_chan_pkg_t *p_flow_chan_pkg)
{
	int reval = 0;
	int lens_id = LENS_CMOUNT_ID;
	/* Fix me, assume the lens are same. */
	lens_param_t lens_param_info = {
		{NULL, NULL, 0, NULL},
	};
	lens_cali_t lens_cali_info = {
		NORMAL_RUN,
		{92},
	};

	/* Fixme, Looks not support multi-vin. */
	do {
		lens_id = p_flow_chan_pkg->len_id;
		do {
			if (reval < 0) {
				break;
			}
			if(img_config_lens_cali(&lens_cali_info) < 0) {
				IFA_ERROR("img_config_lens_cali error!\n");
				reval = -1;
				break;
			}
			if (img_config_lens_info(lens_id) < 0) {
				IFA_ERROR("img_config_lens_info error!\n");
				reval = -1;
				break;
			}
			if (img_load_lens_param(&lens_param_info) < 0) {
				IFA_ERROR("img_load_lens_param error!\n");
				reval = -1;
				break;
			}
			if (img_lens_init() < 0) {
				IFA_ERROR("img_lens_init error!\n");
				reval = -1;
				break;
			}
		} while (0);
	} while (0);

	return reval;
}

int dump_aaa_param(const char* filename, int chan_num)
{
	int fd_aaa_param = -1;

	if((fd_aaa_param = open(filename, O_CREAT | O_TRUNC | O_WRONLY, 0777)) < 0) {
	  	return 0;//direct to return when system reboot
	}
	for(int chan_index=0;chan_index<chan_num;chan_index++){
		awb_config_t p_awb_cfg;
		ae_config_t p_ae_cfg;
		api_adj_stuff_t p_adj_cfg;
		aaa_output_t pre_aaa_output;

		awb_config_dump(&p_awb_cfg,chan_index);
		ae_config_dump(&p_ae_cfg,chan_index);
		adj_api_config_dump(&p_adj_cfg,chan_index);
		aeb_output_dump(&pre_aaa_output,chan_index);

		if(write(fd_aaa_param, &p_awb_cfg, sizeof(awb_config_t)) < 0) {
    	  	IFA_ERROR("awb param write error!\n");
		  	close(fd_aaa_param);
		  	return -1;
    	}
		if(write(fd_aaa_param, &p_ae_cfg, sizeof(ae_config_t)) < 0) {
    	  	IFA_ERROR("ae param write error!\n");
		  	close(fd_aaa_param);
		  	return -1;
    	}
		if(write(fd_aaa_param, &p_adj_cfg, sizeof(api_adj_stuff_t)) < 0) {
    	  	IFA_ERROR("adj param write error!\n");
		  	close(fd_aaa_param);
		  	return -1;
    	}
		if(write(fd_aaa_param, &pre_aaa_output, sizeof(pre_aaa_output)) < 0) {
    	  	IFA_ERROR("aaa output param write error!\n");
		  	close(fd_aaa_param);
		  	return -1;
    	}
	}
    close(fd_aaa_param);
	IFA_INFO("dump aaa param done\n");

	return 0;
}

int load_binary_file(img_gen_info_t *p_img_flow_info,u8 boot_mode)
{
	int reval = 0;
	do {
		if ((reval = load_def_adj_bin(p_img_flow_info)) < 0) {
			IFA_ERROR("load_def_adj_bin error!\n");
			break;
		}
		if ((reval = load_def_aeb_bin(p_img_flow_info,NULL,0)) < 0) {
			IFA_ERROR("load_def_aeb_bin error!\n");
			break;
		}
		if ((reval = load_cc_bin(p_img_flow_info)) < 0) {
			IFA_ERROR("load_cc_bin error!\n");
			break;
		}
		if ((reval = load_aaa_config(p_img_flow_info,&g_lua_iq_config,boot_mode)) < 0) {
			IFA_ERROR("load_aaa_config error!\n");
			break;
		}
		if ((reval = load_calibration_config(p_img_flow_info)) < 0) {
			IFA_ERROR("load_calibration_config error!\n");
			break;
		}
		if ((reval = load_vignette_cali_bin(p_img_flow_info)) < 0) {
			IFA_ERROR("load_calibration_config error!\n");
			break;
		}
		if ((reval = load_lens_params(&p_img_flow_info->flow_chan_pkg[0])) < 0) {
			IFA_ERROR("load_lens_params error!\n");
			break;
		}
		if ((reval = load_nn_data(p_img_flow_info)) < 0) {
			IFA_ERROR("load_nn_blackframe error!\n");
			break;
		}

	} while (0);

	return reval;
}
