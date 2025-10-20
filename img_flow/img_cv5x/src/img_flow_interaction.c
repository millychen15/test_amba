/*
 * img_flow_interaction.c
 *
 * History:
 *   Nov 20, 2019 - [jhchen] created file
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
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>

#include "basetypes.h"
#include "iav_common.h"
#include "iav_vin_ioctl.h"
#include "iav_ioctl.h"
#include "img_struct_arch.h"
#include "img_api_arch.h"
#include "img_flow_func.h"
#include "img_flow_api.h"
#include "img_flow_ver.h"
#include "img_generic_arch.h"

extern int adj_api_config_dump(api_adj_stuff_t* p_adj_cfg,int vin_index);
extern void awb_config_dump(awb_config_t* p_awb_cfg, u32 vin_chan_index);
extern void ae_config_dump(ae_config_t* p_ae_cfg,u32 vin_chan_index);
extern void aeb_output_dump(aaa_output_t* p_aaa_output, u32 index);
extern int adj_set_ir_proc_status(u8 status, int chan_id);
extern int adj_set_ir_proc_threshold(int day_to_night_threshold, int night_to_day_threshold, int chan_id);
extern void get_cur_seq_num(u32 *seq_num, u32 vin_chan_index);

extern img_gen_info_t amba_img_flow_info;

#define SCANF_INT(addr)		do {	\
			if (scanf("%d", addr) <= 0) {	\
				printf("Input error, please enter an integer\n");	\
				return -1;					\
			}							\
		} while (0)


static img_flow_version_t img_flow_version =
{
	.major	= IMG_FLOW_LIB_MAJOR,	/* SDK version 1.5.2 */
	.minor	= IMG_FLOW_LIB_MINOR,
	.patch	= IMG_FLOW_LIB_PATCH,
	.mod_time	= IMG_FLOW_LIB_MOD_TIME,
	.description = "CV5x Image Flow",
};
static int check_chan_index(int chan_id)
{
	int rval = 0;
	int chan_num = amba_img_flow_info.chan_num;
	if(chan_id < 0){
		IFA_ERROR("the chan_id[%d] is too small\n", chan_id);
		rval = -1;
	}else if(chan_id >= chan_num){
		IFA_ERROR("the chan_id[%d] is larger than chan_num[%d]\n", chan_id, chan_num);
		rval = -1;
	}

	return rval;
}
int imgflow_get_flow_version(img_flow_version_t *p_img_flow_version)
{
	int rval = 0;
	do{
		if(p_img_flow_version == NULL){
			IFA_ERROR("the input of imgflow_get_flow_version have NULL pointer\n");
			rval = -1;
			break;
		}
		memcpy(p_img_flow_version, &img_flow_version, sizeof(img_flow_version_t));
	}while(0);

	return rval;
}
int imgflow_algo_get_lib_version(img_lib_version_t *p_img_algo_info)
{
	int rval = 0;
	do{
		if(p_img_algo_info == NULL){
			IFA_ERROR("the input of imgflow_algo_get_lib_version have NULL pointer\n");
			rval = -1;
			break;
		}
		img_algo_get_lib_version(p_img_algo_info);
	}while(0);

	return rval;
}
int imgflow_get_adj_param_version(img_version_t *p_adj_version, int chan_id)
{
	int rval = 0;
	do{
		if(p_adj_version == NULL){
			IFA_ERROR("the input of imgflow_get_adj_param_version have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(get_adj_version_info(&amba_img_flow_info, p_adj_version, chan_id) < 0){
			IFA_ERROR("get_adj_version_info\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
int imgflow_get_aeb_param_version(img_version_t *p_aeb_version, int chan_id)
{
	int rval = 0;
	do{
		if(p_aeb_version == NULL){
			IFA_ERROR("the input of imgflow_get_aeb_param_version have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(get_aeb_version_info(&amba_img_flow_info,p_aeb_version, chan_id) < 0){
			IFA_ERROR("get_aeb_version_info\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
int imgflow_set_algo_log_level(int level)
{
	int rval = 0;
	if(img_set_log_level(level) < 0){
		IFA_ERROR("imgflow_set_algo_log_level\n");
		rval = -1;
	}

	return rval;
}
int imgflow_set_flow_log_level(int level)
{
	if(img_gen_set_log_level(level) < 0){
		IFA_ERROR("imgflow_set_flow_log_level\n");
		return -1;
	}

	return 0;
}
int imgflow_get_flow_chan_num(int *p_num)
{
	int rval =0;
	do{
		if(p_num == NULL){
			IFA_ERROR("the input of imgflow_get_flow_chan_num have NULL pointer\n");
			rval = -1;
			break;
		}
		*p_num = amba_img_flow_info.chan_num;
	}while(0);

	return rval;
}
int imgflow_dump_algo_config(const char *p_lua_file, int chan_id)
{
	int rval = 0;
	awb_config_t awb_cfg;
	ae_config_t ae_cfg;
	api_adj_stuff_t adj_cfg;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		awb_config_dump(&awb_cfg, chan_id);
		ae_config_dump(&ae_cfg, chan_id);
		if(adj_api_config_dump(&adj_cfg, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		//output to console if p_lua_file = NULL
		if(write_algo_config_to_file(&ae_cfg, &awb_cfg, &adj_cfg, p_lua_file) < 0){
			IFA_ERROR("write_algo_config_to_file\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
int imgflow_get_video_freeze(int *p_freeze_flag, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_cfg;
	do{
		if(p_freeze_flag == NULL){
			IFA_ERROR("the input of imgflow_get_video_freeze have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_cfg, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_freeze_flag = adj_cfg.video_freeze_enable;
	}while(0);

	return rval;
}
int imgflow_set_video_freeze(int freeze_flag, int chan_id)
{
	int rval = 0;
	int video_freeze_enable[IMG_MAX_VIN_CHANNEL_NUM] = {0};
	do{
		video_freeze_enable[chan_id] = freeze_flag;
		if(img_enable_video_freeze(video_freeze_enable, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("video freeze error: chan[%d] %s fails....\n", chan_id, freeze_flag ? "freeze" : "resume");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}

int imgflow_get_video_pts(u32 *pts, int chan_id)
{
	int rval = 0;
	do {
		if (pts == NULL) {
			IFA_ERROR("imgflow_get_video_pts has invalid pointer!\n");
			rval = -1;
			break;
		}
		get_cur_seq_num(pts, chan_id);
	} while(0);

	return rval;
}

/****************************************************************************************************
*****************************************  Adjustment Settings   ************************************
****************************************************************************************************/
int imgflow_get_adj_status(int *p_status, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_status == NULL){
			IFA_ERROR("the input of imgflow_get_adj_status have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_status = adj_stuff.adj_enable;
	}while(0);

	return rval;
}
int imgflow_set_adj_status(int status, int chan_id)
{
	int rval = 0, i;
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	int adj_status[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			adj_status[i] = adj_config[i].adj_enable;
		}
		adj_status[chan_id] = !!status;
		if(img_enable_adj(adj_status, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_enable_adj\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Fake linear mode Setting
 ****************************************************/
int imgflow_get_fake_linear_mode(int *p_fake_linear_mode, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_fake_linear_mode == NULL){
			IFA_ERROR("the input of imgflow_get_fake_linear_mode have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_fake_linear_mode = adj_stuff.fake_linear_mode;
	}while(0);

	return rval;
}
int imgflow_set_fake_linear_mode(int fake_linear_mode, int chan_id)
{
	int rval = 0, i;
	int if_value[IMG_MAX_VIN_CHANNEL_NUM];
	api_adj_stuff_t image_prop[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	int aaa_flow_type = amba_img_flow_info.flow_chan_pkg[chan_id].img_cfg.amba_aaa_flow_type;
	int fd_iav = amba_img_flow_info.fd_iav;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(aaa_flow_type < AMBA_AAA_FLOW_FOR_2X){
			IFA_ERROR("[fake_linear_mode] only works when it's 2X or 3X HDR!\n");
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(image_prop) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			if_value[i] = image_prop[i].fake_linear_mode;
		}
		if_value[chan_id] = !!fake_linear_mode;
		if(img_set_fake_linear_mode(fd_iav, if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_fake_linear_mode\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Color style Settings
 ****************************************************/
int imgflow_get_color_style(img_color_style *p_color_style, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_color_style == NULL){
			IFA_ERROR("the input of imgflow_get_color_style have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_color_style = adj_stuff.rgb2yuv_style;
	}while(0);

	return rval;
}
int imgflow_set_color_style(img_color_style color_style, int chan_id)
{
	int rval = 0, i;
	img_color_style if_value[IMG_MAX_VIN_CHANNEL_NUM];
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(color_style < IMG_COLOR_TV || color_style >= IMG_COLOR_NUMBER){
			IFA_INFO("The value[%d] is invalid\n", color_style);
			IFA_INFO("Please input the valid value, the range of img_color_style is [%d, %d]\n",
				IMG_COLOR_TV, IMG_COLOR_CUSTOM);
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			if_value[i] = adj_config[i].rgb2yuv_style;
		}
		if_value[chan_id] = color_style;
		if(img_set_color_style(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_color_style\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Black white mode Settings
 ****************************************************/
int imgflow_get_bw_mode(int *p_mode, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_mode == NULL){
			IFA_ERROR("the input of imgflow_get_bw_mode have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_mode = adj_stuff.bw_mode;
	}while(0);

	return rval;
}
int imgflow_set_bw_mode(int mode, int chan_id)
{
	int rval = 0, i;
	int if_value[IMG_MAX_VIN_CHANNEL_NUM];
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			if_value[i] = adj_config[i].bw_mode;
		}
		if_value[chan_id] = !!mode;
		if(img_set_bw_mode(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_bw_mode\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Brightness Settings
 ****************************************************/
int imgflow_get_color_brightness(int *p_brightness, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_brightness == NULL){
			IFA_ERROR("the input of imgflow_get_color_brightness have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_brightness = adj_stuff.img_property.brightness;
	}while(0);

	return rval;
}
int imgflow_set_color_brightness(int brightness, int chan_id)
{
	int rval = 0, i;
	int if_value[IMG_MAX_VIN_CHANNEL_NUM];
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(brightness < IF_BRIGHTNESS_MIN || brightness > IF_BRIGHTNESS_MAX){
			IFA_INFO("The value[%d] is invalid\n", brightness);
			IFA_INFO("Please input the valid value, the range of brightness is [%d, %d]\n",
				IF_BRIGHTNESS_MIN, IF_BRIGHTNESS_MAX);
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			if_value[i] = adj_config[i].img_property.brightness;
		}
		if_value[chan_id] = brightness;
		if(img_set_color_brightness(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_color_brightness\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Saturation Settings
 ****************************************************/
int imgflow_get_color_saturation(int *p_saturation, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_saturation == NULL){
			IFA_ERROR("the input of imgflow_get_color_saturation have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_saturation = adj_stuff.img_property.saturation;
	}while(0);

	return rval;
}
int imgflow_set_color_saturation(int saturation, int chan_id)
{
	int rval = 0, i;
	int if_value[IMG_MAX_VIN_CHANNEL_NUM];
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(saturation < IF_SATURATION_MIN || saturation > IF_SATURATION_MAX){
			IFA_INFO("The value[%d] is invalid\n", saturation);
			IFA_INFO("Please input the valid value, the range of saturation is [%d, %d]\n",
				IF_SATURATION_MIN, IF_SATURATION_MAX);
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			if_value[i] = adj_config[i].img_property.saturation;
		}
		if_value[chan_id] = saturation;
		if(img_set_color_saturation(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_color_saturation\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Hue Settings
 ****************************************************/
int imgflow_get_color_hue(int *p_hue, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_hue == NULL){
			IFA_ERROR("the input of imgflow_get_color_hue have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_hue = adj_stuff.img_property.hue;
	}while(0);

	return rval;
}
int imgflow_set_color_hue(int hue, int chan_id)
{
	int rval = 0, i;
	int if_value[IMG_MAX_VIN_CHANNEL_NUM];
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(hue < IF_HUE_MIN || hue > IF_HUE_MAX){
			IFA_INFO("The value[%d] is invalid\n", hue);
			IFA_INFO("Please input the valid value, the range of hue is [%d, %d]\n",
				IF_HUE_MIN,IF_HUE_MAX);
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			if_value[i] = adj_config[i].img_property.hue;
		}
		if_value[chan_id] = hue;
		if(img_set_color_hue(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_color_hue\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Contrast Settings
 ****************************************************/
int imgflow_get_contrast(int *p_contrast, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_contrast == NULL){
			IFA_ERROR("the input of imgflow_get_contrast have NULL pointer\n");
			rval = -1;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_contrast = adj_stuff.img_property.contrast_config.strength;
	}while(0);

	return rval;
}
int imgflow_set_contrast(int contrast, int chan_id)
{
	int rval = 0, i;
	contrast_config_t contrast_cfg[IMG_MAX_VIN_CHANNEL_NUM];
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(contrast < IF_CONTRAST_MIN || contrast > IF_CONTRAST_MAX){
			IFA_INFO("The value[%d] is invalid\n", contrast);
			IFA_INFO("Please input the valid value, the range of contrast_strength is [%d, %d]\n",
				IF_CONTRAST_MIN, IF_CONTRAST_MAX);
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			contrast_cfg[i].mode = adj_config[i].img_property.contrast_config.mode;
			contrast_cfg[i].strength = adj_config[i].img_property.contrast_config.strength;
		}
		contrast_cfg[chan_id].strength = contrast;
		if(img_set_contrast(contrast_cfg, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_color_contrast\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Sharpness Settings
 ****************************************************/
int imgflow_get_sharpening_strength(u32 *p_strength, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_strength == NULL){
			IFA_ERROR("the input of imgflow_get_sharpening_strength is NULL\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_strength = adj_stuff.shp_str_level;
	}while(0);

	return rval;
}
int imgflow_set_sharpening_strength(int strength, int chan_id)
{
	int rval = 0, i;
	int if_value[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(strength < IF_SHARPEN_STRENGTH_MIN || strength > IF_SHARPEN_STRENGTH_MAX){
			IFA_INFO("The value[%d] is invalid\n", strength);
			IFA_INFO("Please input the valid value, the range of sharpening_strength is [%d, %d]\n",
				IF_SHARPEN_STRENGTH_MIN, IF_SHARPEN_STRENGTH_MAX);
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			if_value[i] = adj_config[i].shp_str_level;
		}
		if_value[chan_id] = strength;
		if(img_set_sharpening_strength(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_sharpening_strength\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
int imgflow_get_sharpen_property_ratio(sharpen_property_t* p_shp_property, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_shp_property == NULL){
			IFA_ERROR("the input of imgflow_get_sharpen_property_ratio have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_shp_property = adj_stuff.sharpen_property;
	}while(0);

	return rval;
}
int imgflow_set_sharpen_property_ratio(sharpen_property_t shp_property, int chan_id)
{
	int rval = 0, i;
	sharpen_property_t if_value[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			memcpy(&if_value[i], &adj_config[i].sharpen_property, sizeof(sharpen_property_t));
		}
		memcpy(&if_value[chan_id], &shp_property, sizeof(sharpen_property_t));
		if(img_set_sharpen_property_ratio(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_sharpen_property_ratio\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Mctf Settings
 ****************************************************/
int imgflow_get_mctf_strength(u32 *p_strength, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_strength == NULL){
			IFA_ERROR("the input of imgflow_get_mctf_strength have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_strength = adj_stuff.mctf_str_level;
	}while(0);

	return rval;
}
int imgflow_set_mctf_strength(int strength, int chan_id)
{
	int rval = 0, i;
	int if_value[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(strength < IF_MCTF_STRENGTH_MIN || strength > IF_MCTF_STRENGTH_MAX){
			IFA_INFO("The value[%d] is invalid\n", strength);
			IFA_INFO("Please input the valid value, the range of mctf_strength is [%d, %d]\n",
				IF_MCTF_STRENGTH_MIN, IF_MCTF_STRENGTH_MAX);
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			if_value[i] = adj_config[i].mctf_str_level;
		}
		if_value[chan_id] = strength;
		if(img_set_mctf_strength(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_mctf_strength\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
int imgflow_get_mctf_property_ratio(mctf_property_t *p_mctf_property, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_mctf_property == NULL){
			IFA_ERROR("the input of imgflow_get_mctf_property_ratio have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_mctf_property = adj_stuff.mctf_property;
	}while(0);

	return rval;
}
int imgflow_set_mctf_property_ratio(mctf_property_t mctf_property, int chan_id)
{
	int rval = 0, i;
	mctf_property_t if_value[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			memcpy(&if_value[i], &adj_config[i].mctf_property, sizeof(mctf_property_t));
		}
		memcpy(&if_value[chan_id], &mctf_property, sizeof(mctf_property_t));
		if(img_set_mctf_property_ratio(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_mctf_property_ratio\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Whitebalance ratio Settings
 ****************************************************/
int imgflow_get_wb_property_ratio(wb_ratio_t *p_wb_property_ratio, int chan_id)
{
	int rval = 0;
	wb_ratio_t wb_ratio[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(p_wb_property_ratio == NULL){
			IFA_ERROR("the input of imgflow_get_wb_property_ratio have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_wb_property_ratio(wb_ratio) < 0){
			IFA_ERROR("img_get_wb_property_ratio\n");
			rval = -1;
			break;
		}
		p_wb_property_ratio->wb_r_ratio = wb_ratio[chan_id].wb_r_ratio;
		p_wb_property_ratio->wb_b_ratio = wb_ratio[chan_id].wb_b_ratio;
	}while(0);

	return rval;
}
int imgflow_set_wb_property_ratio(wb_ratio_t wb_property_ratio, int chan_id)
{
	int rval = 0, i;
	wb_ratio_t wb_ratio[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			wb_ratio[i].wb_r_ratio = adj_config[i].wb_ratio.wb_r_ratio;
			wb_ratio[i].wb_b_ratio = adj_config[i].wb_ratio.wb_b_ratio;
		}
		wb_ratio[chan_id].wb_r_ratio = wb_property_ratio.wb_r_ratio;
		wb_ratio[chan_id].wb_b_ratio = wb_property_ratio.wb_b_ratio;
		if(img_set_wb_property_ratio(wb_ratio, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_wb_property_ratio\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Contrast_enhancement_input Settings
 ****************************************************/
int imgflow_get_ce_input_cntl(ce_input_cntl_t *p_input_cntl, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_input_cntl == NULL){
			IFA_ERROR("the input of imgflow_get_ce_input_cntl have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		memcpy(p_input_cntl, &adj_stuff.input_table_cntl, sizeof(ce_input_cntl_t));
	}while(0);

	return rval;
}
int imgflow_set_ce_input_cntl(ce_input_cntl_t input_cntl, int chan_id)
{
	int rval = 0, i;
	ce_input_cntl_t ce_input[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			memcpy(&ce_input[i], &adj_config[i].input_table_cntl, sizeof(ce_input_cntl_t));
		}
		memcpy(&ce_input[chan_id], &input_cntl, sizeof(ce_input_cntl_t));
		if(img_set_ce_input_cntl(ce_input, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_ce_input_cntl\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Contrast_enhancement_output Settings
 ****************************************************/
int imgflow_get_ce_output_cntl(ce_output_cntl_t *p_output_cntl, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_output_cntl == NULL){
			IFA_ERROR("the input of imgflow_get_ce_output_cntl have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		memcpy(p_output_cntl, &adj_stuff.output_table_cntl, sizeof(ce_output_cntl_t));
	}while(0);

	return rval;
}
int imgflow_set_ce_output_cntl(ce_output_cntl_t output_cntl, int chan_id)
{
	int rval = 0, i;
	ce_output_cntl_t ce_output[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t api_adj_stuff[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(api_adj_stuff) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			memcpy(&ce_output[i], &api_adj_stuff[i].output_table_cntl, sizeof(ce_output_cntl_t));
		}
		memcpy(&ce_output[chan_id], &output_cntl, sizeof(ce_output_cntl_t));
		if(img_set_ce_output_cntl(ce_output, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_ce_output_cntl\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Contrast_enhancement_boost Settings
 ****************************************************/
int imgflow_get_ce_boost_cntl(ce_boost_cntl_t *p_boost_cntl, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_boost_cntl == NULL){
			IFA_ERROR("the input of imgflow_get_ce_boost_cntl have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		memcpy(p_boost_cntl, &adj_stuff.boost_table_cntl, sizeof(ce_boost_cntl_t));
	}while(0);

	return rval;
}
int imgflow_set_ce_boost_cntl(ce_boost_cntl_t boost_cntl, int chan_id)
{
	int rval = 0, i;
	ce_boost_cntl_t ce_boost[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t api_adj_stuff[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(api_adj_stuff) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			memcpy(&ce_boost[i], &api_adj_stuff[i].boost_table_cntl, sizeof(ce_boost_cntl_t));
		}
		memcpy(&ce_boost[chan_id], &boost_cntl, sizeof(ce_boost_cntl_t));
		if(img_set_ce_boost_cntl(ce_boost, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_ce_boost_cntl\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	CE coring strength ratio settings
 ****************************************************/
int imgflow_get_ce_coring_strength_ratio(ce_coring_cntl_t* p_coring_strength,int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_coring_strength == NULL){
			IFA_ERROR("the input of imgflow_get_ce_coring_strength_ratio have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		*p_coring_strength = adj_stuff.coring_strength_cntl;
	}while(0);

	return rval;
}
int imgflow_set_ce_coring_strength_ratio(ce_coring_cntl_t coring_strength, int chan_id)
{
	int rval = 0, i;
	ce_coring_cntl_t if_value[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t adj_config[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_adj_config_info(adj_config) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			memcpy(&if_value[i], &adj_config[i].coring_strength_cntl, sizeof(ce_coring_cntl_t));
		}
		memcpy(&if_value[chan_id], &coring_strength, sizeof(ce_coring_cntl_t));
		if(img_set_ce_coring_strength_ratio(if_value, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_ce_coring_strength_ratio\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Defog strength Settings
 ****************************************************/
int imgflow_get_defog_cntl(defog_cntl_t *p_defog_cntl, int chan_id)
{
	int rval = 0;
	api_adj_stuff_t adj_stuff;
	do{
		if(p_defog_cntl == NULL){
			IFA_ERROR("the input of imgflow_get_defog_cntl have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_api_config_dump(&adj_stuff, chan_id) < 0){
			IFA_ERROR("adj_api_config_dump\n");
			rval = -1;
			break;
		}
		memcpy(p_defog_cntl, &adj_stuff.defog_str_cntl, sizeof(defog_cntl_t));
	}while(0);

	return rval;
}
int imgflow_set_defog_cntl(defog_cntl_t defog_cntl, int chan_id)
{
	int rval = 0, i;
	defog_cntl_t defog_smooth[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	api_adj_stuff_t api_adj_stuff[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		for(i = 0; i < DEFOG_STR_SIZE; i++){
			if((int)defog_cntl.defog_str[i] < IF_DEFOG_STRENGTH_MIN || (int)defog_cntl.defog_str[i] > IF_DEFOG_STRENGTH_MAX){
				IFA_INFO("The value[%d] is invalid\n", defog_cntl.defog_str[i]);
				IFA_INFO("Please input the valid value, the range of defog_strength is [%d, %d]\n",
					IF_DEFOG_STRENGTH_MIN, IF_DEFOG_STRENGTH_MAX);
				break;
			}
		}
		if(img_get_adj_config_info(api_adj_stuff) < 0){
			IFA_ERROR("img_get_adj_config_info\n");
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			memcpy(&defog_smooth[i], &api_adj_stuff[i].defog_str_cntl, sizeof(defog_cntl_t));
		}
		memcpy(&defog_smooth[chan_id], &defog_cntl, sizeof(defog_cntl_t));
		if(img_set_defog_cntl(defog_smooth, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_defog_cntl\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************************************************************
*****************************************  AWB Settings   *******************************************
****************************************************************************************************/
int imgflow_get_awb_status(int *p_status, int chan_id)
{
	int rval =0;
	awb_config_t awb_cfg;
	do{
		if(p_status == NULL){
			IFA_ERROR("the input of imgflow_get_awb_status have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		awb_config_dump(&awb_cfg, chan_id);
		*p_status = awb_cfg.api_awb_stuff.awb_enable;
	}while(0);

	return rval;
}
int imgflow_set_awb_status(int status, int chan_id)
{
	int rval = 0, i;
	awb_config_t awb_cfg;
	int awb_status[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			awb_config_dump(&awb_cfg, i);
			awb_status[i] = awb_cfg.api_awb_stuff.awb_enable;
		}
		awb_status[chan_id] = !!status;
		if(img_enable_awb(awb_status, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_enable_awb\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}

/****************************************************
 *	AWB method Settings
 ****************************************************/
int imgflow_get_awb_method(awb_work_method_t *p_wb_method, int chan_id)
{
	int rval = 0;
	awb_config_t awb_cfg;
	do{
		if(p_wb_method == NULL){
			IFA_ERROR("the input of imgflow_get_awb_method have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		awb_config_dump(&awb_cfg, chan_id);
		*p_wb_method = awb_cfg.api_awb_stuff.awb_method;
	}while(0);

	return rval;
}
int imgflow_set_awb_method(awb_work_method_t wb_method, int chan_id)
{
	int rval = 0;
	awb_work_method_t img_wb_method[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(wb_method < AWB_NORMAL || wb_method > AWB_GREY_WORLD){
			IFA_INFO("The value[%d] is invalid\n", wb_method);
			IFA_INFO("Please input the valid value, the range of awb_method is [%d, %d]\n",
				AWB_NORMAL, AWB_GREY_WORLD);
			break;
		}
		if((img_get_awb_method(img_wb_method)) < 0){
			IFA_ERROR("img_get_awb_method\n");
			rval = -1;
			break;
		}
		//printf("**imgflow_set_awb_method-5\n");
		getchar();
		img_wb_method[chan_id] = wb_method;
		if(img_set_awb_method(img_wb_method, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("(img_set_awb_method\n");
			rval = -1;
			break;
		}
		//printf("**imgflow_set_awb_method-7\n");
		getchar();
	}while(0);
	return rval;
}
/****************************************************
 *	AWB mode Settings
 ****************************************************/
int imgflow_get_awb_mode(awb_control_mode_t *p_wb_mode, int chan_id)
{
	int rval = 0;
	awb_config_t awb_cfg;
	do{
		if(p_wb_mode == NULL){
			IFA_ERROR("the input of imgflow_get_awb_mode have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		awb_config_dump(&awb_cfg, chan_id);
		*p_wb_mode = awb_cfg.api_awb_stuff.awb_mode;
	}while(0);

	return rval;
}
int imgflow_set_awb_mode(awb_control_mode_t wb_mode, int chan_id)
{
	int rval = 0;
	awb_work_method_t img_wb_method[IMG_MAX_VIN_CHANNEL_NUM];
	awb_control_mode_t img_wb_mode[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if((img_get_awb_method(img_wb_method)) < 0){
			IFA_ERROR("img_get_awb_method\n");
			rval = -1;
			break;
		}
		if(img_wb_method[chan_id] != AWB_NORMAL){
			IFA_ERROR("[%d]only set in Normal method.\n", img_wb_method[chan_id]);
			rval = -1;
			break;
		}
		if(wb_mode < WB_AUTOMATIC || wb_mode > WB_OUTDOOR){
			IFA_INFO("The value[%d] is invalid\n", wb_mode);
			IFA_INFO("Please input the valid value, the range of awb_mode is [%d, %d]\n",
				WB_AUTOMATIC,WB_OUTDOOR);
			break;
		}
		if((img_get_awb_mode(img_wb_mode)) < 0){
			IFA_ERROR("img_get_awb_mode\n");
			rval = -1;
			break;
		}
		img_wb_mode[chan_id] = wb_mode;
		if(img_set_awb_mode(img_wb_mode, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_awb_mode\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	AWB enviroment Settings
 ****************************************************/
int imgflow_get_awb_env(awb_environment_t *p_wb_env, int chan_id)
{
	int rval = 0;
	awb_config_t awb_cfg;
	do{
		if(p_wb_env == NULL){
			IFA_ERROR("the input of imgflow_get_awb_env have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		awb_config_dump(&awb_cfg, chan_id);
		*p_wb_env = awb_cfg.api_awb_stuff.awb_env;
	}while(0);

	return rval;
}
int imgflow_set_awb_env(awb_environment_t wb_env, int chan_id)
{
	int rval = 0;
	awb_environment_t img_wb_env[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(wb_env < WB_ENV_INDOOR || wb_env > WB_ENV_AUTOMATIC){
			IFA_INFO("The value[%d] is invalid\n", wb_env);
			IFA_INFO("Please input the valid value, the range of awb_env is [%d, %d]\n",
				WB_ENV_INDOOR,WB_ENV_AUTOMATIC);
			break;
		}
		if((img_get_awb_env(img_wb_env)) < 0){
			IFA_ERROR("img_get_awb_env\n");
			rval = -1;
			break;
		}
		img_wb_env[chan_id] = wb_env;
		if(img_set_awb_env(img_wb_env, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_awb_env\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	AWB failure remedy Settings
 ****************************************************/
int imgflow_get_awb_failure_remedy(awb_failure_remedy_t *p_wb_fail_remedy, int chan_id)
{
	int rval = 0;
	awb_config_t awb_cfg;
	do{
		if(p_wb_fail_remedy == NULL){
			IFA_ERROR("the input of imgflow_get_awb_failure_remedy have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		awb_config_dump(&awb_cfg, chan_id);
		*p_wb_fail_remedy = awb_cfg.api_awb_stuff.awb_failure_remedy;
	}while(0);

	return rval;
}
int imgflow_set_awb_failure_remedy(awb_failure_remedy_t wb_fail_remedy, int chan_id)
{
	int rval = 0, i;
	int chan_num = amba_img_flow_info.chan_num;
	awb_failure_remedy_t img_wb_fail[IMG_MAX_VIN_CHANNEL_NUM];
	awb_config_t awb_cfg;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(wb_fail_remedy < AWB_FAIL_DO_NOTHING || wb_fail_remedy > AWB_FAIL_CONST_GAIN){
			IFA_INFO("The value[%d] is invalid\n", wb_fail_remedy);
			IFA_INFO("Please input the valid value, the range of awb_failure_remedy is [%d, %d]\n",
				AWB_FAIL_DO_NOTHING, WB_ENV_AUTOMATIC);
			break;
		}
		for(i = 0; i < chan_num; i++){
			awb_config_dump(&awb_cfg, i);
			img_wb_fail[i] = awb_cfg.api_awb_stuff.awb_failure_remedy;
		}
		img_wb_fail[chan_id] = wb_fail_remedy;
		if(img_set_awb_failure_remedy(img_wb_fail, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	AWB speed Settings
 ****************************************************/
int imgflow_get_awb_speed(int *p_wb_speed, int chan_id)
{
	int rval = 0;
	awb_config_t awb_cfg;
	do{
		if(p_wb_speed == NULL){
			IFA_ERROR("the input of imgflow_get_awb_speed have NULL pointer\n");
			return -1;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		awb_config_dump(&awb_cfg, chan_id);
		*p_wb_speed = awb_cfg.api_awb_stuff.awb_speed;
	}while(0);

	return rval;
}
int imgflow_set_awb_speed(int wb_speed, int chan_id)
{
	int rval = 0, i;
	int chan_num = amba_img_flow_info.chan_num;
	u8 img_wb_speed[IMG_MAX_VIN_CHANNEL_NUM];
	awb_config_t awb_cfg;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(wb_speed < IF_AWB_SPEED_MIN || wb_speed > IF_AWB_SPEED_MAX){
			IFA_INFO("The value[%d] is invalid\n", wb_speed);
			IFA_INFO("Please input the valid value, the range of awb_failure_remedy is [%d, %d]\n",
				IF_AWB_SPEED_MIN, IF_AWB_SPEED_MAX);
			break;
		}
		for(i = 0; i < chan_num; i++){
			awb_config_dump(&awb_cfg, i);
			img_wb_speed[i] = awb_cfg.api_awb_stuff.awb_speed;
		}
		img_wb_speed[chan_id] = wb_speed;
		if(img_set_awb_speed(img_wb_speed, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_awb_speed\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	AWB manual gain Settings
 ****************************************************/
int imgflow_get_awb_manual_gain(wb_gain_t *p_gain, int chan_id)
{
	int rval = 0;
	wb_gain_t wb_gain[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(p_gain == NULL){
			IFA_ERROR("the input of flow_get_awb_manual_gain have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_awb_manual_gain(wb_gain) < 0){
			IFA_ERROR("img_get_awb_manual_gain\n");
			rval = -1;
			break;
		}
		memcpy(p_gain, &wb_gain[chan_id], sizeof(wb_gain_t));

	}while(0);
	
	return rval;
}
/****************************************************
 *	AWB custom gain Settings
 ****************************************************/
int imgflow_set_awb_custom_gain(wb_gain_t gain, int chan_id)
{
	int rval = 0, i;
	int chan_num = amba_img_flow_info.chan_num;
	wb_gain_t wb_gain[IMG_MAX_VIN_CHANNEL_NUM];
	awb_config_t awb_cfg;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			awb_config_dump(&awb_cfg, i);
			wb_gain[i] = awb_cfg.api_awb_stuff.cus_gain;
		}
		wb_gain[chan_id] = gain;
		if(img_set_awb_custom_gain(wb_gain, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_awb_custom_gain\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	ADJ color correction Settings
 ****************************************************/
int imgflow_set_color_setting(color_setting_t setting, int chan_id)
{
	int rval =0;
	color_setting_t color_setting[IMG_MAX_VIN_CHANNEL_NUM] = {0};

	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		memcpy(&color_setting, &setting, sizeof(color_setting_t));
		if(img_set_color_setting(color_setting, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_color_setting\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************************************************************
*****************************************  AE Settings   ********************************************
****************************************************************************************************/
int imgflow_get_ae_status(int *p_status, int chan_id)
{
	int rval =0;
	ae_config_t ae_config;
	do{
		if(p_status == NULL){
			IFA_ERROR("the input of imgflow_get_ae_status have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		ae_config_dump(&ae_config, chan_id);
		*p_status = ae_config.api_ae_stuff.ae_enable;
	}while(0);

	return rval;
}
int imgflow_set_ae_status(int status, int chan_id)
{
	int rval = 0, i;
	ae_config_t ae_config;
	int ae_status[IMG_MAX_VIN_CHANNEL_NUM];
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			ae_config_dump(&ae_config, i);
			ae_status[i] = ae_config.api_ae_stuff.ae_enable;
		}
		ae_status[chan_id] = !!status;
		if(img_enable_ae(ae_status, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_enable_ae\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	AE target ratio Settings
 ****************************************************/
int imgflow_get_ae_target_ratio(int *p_ae_target_ratio, int chan_id)
{
	int rval = 0;
	u16 target_ratio[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(p_ae_target_ratio == NULL){
			IFA_ERROR("the input of imgflow_get_ae_target_ratio have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_ae_target_ratio(target_ratio) < 0){
			IFA_ERROR("img_get_ae_target_ratio\n");
			rval = -1;
			break;
		}
		*p_ae_target_ratio = target_ratio[chan_id];//unit=1024
	}while(0);

	return rval;
}
int imgflow_set_ae_target_ratio(int ae_target_ratio, int chan_id)
{
	int rval = 0;
	u16 target_ratio[IMG_MAX_VIN_CHANNEL_NUM];//unit=1024
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if((ae_target_ratio < IF_AE_TARGET_RATIO_MIN) || (ae_target_ratio > IF_AE_TARGET_RATIO_MAX)){
			IFA_INFO("The value[%d] is invalid\n", ae_target_ratio);
			IFA_INFO("Please input the valid value, the range of ae_target_range is [%d, %d]\n",
				IF_AE_TARGET_RATIO_MIN,IF_AE_TARGET_RATIO_MAX);
			break;
		}
		if(img_get_ae_target_ratio(target_ratio) < 0){
			IFA_ERROR("img_get_ae_target_ratio\n");
			rval = -1;
			break;
		}
		target_ratio[chan_id] = (u16)ae_target_ratio;
		if(img_set_ae_target_ratio(target_ratio, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_ae_target_ratio\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	AE target adjustment range Settings
 ****************************************************/
int imgflow_get_ae_target_adj(int *p_target_adj, int chan_id)
{
	int rval = 0;
	ae_config_t p_ae_cfg;
	do{
		if(p_target_adj == NULL){
			IFA_ERROR("the input of imgflow_get_ae_target_adj have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		ae_config_dump(&p_ae_cfg, chan_id);
		*p_target_adj = p_ae_cfg.api_ae_stuff.ae_target_adj;
	}while(0);

	return rval;
}
int imgflow_set_ae_target_adj(int target_adj, int chan_id)
{
	int rval = 0, i;
	u8 ae_target_adj[IMG_MAX_VIN_CHANNEL_NUM];
	ae_config_t p_ae_cfg;
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if((target_adj < IF_TARGET_ADJ_MIN) || (target_adj > IF_TARGET_ADJ_MAX)){
			IFA_INFO("The value[%d] is invalid\n", target_adj);
			IFA_INFO("Please input the valid value, the range of ae_target_adj is [%d, %d]\n",
				IF_TARGET_ADJ_MIN,IF_TARGET_ADJ_MAX);
			break;
		}
		for(i = 0; i < chan_num; i++){
			ae_config_dump(&p_ae_cfg, i);
			ae_target_adj[i] = p_ae_cfg.api_ae_stuff.ae_target_adj;
		}
		ae_target_adj[chan_id] = (u8)target_adj;
		if(img_set_ae_target_adj(ae_target_adj, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_ae_target_adj\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Shutter time Settings
 ****************************************************/
int imgflow_get_sensor_shutter_time(int *p_shutter_time, int chan_id)
{
	int rval = 0, i;
	img_gen_chan_pkg_t *img_flow_chan_s = &amba_img_flow_info.flow_chan_pkg[chan_id];
	img_config_info_t *img_config = &img_flow_chan_s->img_cfg;

	struct vindev_shutter vsrc_shutter = {0};
	hdr_shutter_gp_t vsrc_sht_gp;
	int exposure_num = img_config->expo_num;
	do {
		if(p_shutter_time == NULL){
			IFA_ERROR("the input of imgflow_get_sensor_shutter_time have NULL poniter\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(exposure_num > MIN_HDR_EXPOSURE_NUM){//hdr mode
			if(img_get_hdr_sensor_shutter_group(amba_img_flow_info.fd_iav, &vsrc_sht_gp, chan_id) < 0){
				IFA_ERROR("img_get_hdr_sensor_shutter_group\n");
				rval = -1;
				break;
			}
			memcpy(p_shutter_time, &vsrc_sht_gp.shutter_info, exposure_num*sizeof(u32));
			for(i = 0; i < exposure_num; ++i){
				p_shutter_time[i] = p_shutter_time[i] * img_flow_chan_s->vin_aaa_info.line_time;//row2time
			}
		}else{//linear mode
			vsrc_shutter.vsrc_id = img_config->vsrc_id;
			vsrc_shutter.vsrc_ctx = img_flow_chan_s->vsrc_ctx;
			if(ioctl(amba_img_flow_info.fd_iav, IAV_IOC_VIN_GET_SHUTTER, &vsrc_shutter) < 0){
				perror("IAV_IOC_VIN_GET_SHUTTER");
				rval = -1;
				break;
			}
			p_shutter_time[0] = vsrc_shutter.shutter;//shuttertime
		}
		if(p_shutter_time[0] == 0){
			IFA_ERROR("AE is not ready or get incorrect value!\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
int imgflow_set_sensor_shutter_time(int *p_shutter_time, int chan_id)
{
	int rval = 0, i;
	img_gen_chan_pkg_t *img_flow_chan_s = &amba_img_flow_info.flow_chan_pkg[chan_id];
	int expo_num = img_flow_chan_s->img_cfg.expo_num;
	int shutter_time[MAX_EXPOSURE_NUM] = {0};

	struct vindev_shutter vsrc_shutter = {0};
	hdr_sensor_gp_t sht_agc_gp;
	do{
		if(p_shutter_time == NULL){
			IFA_ERROR("the input of imgflow_set_sensor_shutter_time have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(expo_num > MIN_HDR_EXPOSURE_NUM){//hdr
			if(img_get_hdr_sensor_agc_group(amba_img_flow_info.fd_iav, &sht_agc_gp.agc_gp, chan_id) < 0){
				IFA_ERROR("img_get_hdr_sensor_agc_group\n");
				rval = -1;
				break;
			}
			for(i = 0; i < expo_num; ++i){
				shutter_time[i] = DIV_ROUND(p_shutter_time[i], img_flow_chan_s->vin_aaa_info.line_time);//time2row
			}
			memcpy(&sht_agc_gp.shutter_gp, shutter_time, expo_num*sizeof(u32));
			sht_agc_gp.expo_num = expo_num;
			if(img_set_hdr_sensor_shutter_agc_group(amba_img_flow_info.fd_iav, &sht_agc_gp, chan_id) < 0){
				IFA_ERROR("img_set_hdr_sensor_shutter_agc_group\n");
				rval = -1;
				break;
			}
		}else{//linear
			vsrc_shutter.vsrc_id = img_flow_chan_s->img_cfg.vsrc_id;
			vsrc_shutter.vsrc_ctx = img_flow_chan_s->vsrc_ctx;
			vsrc_shutter.shutter = p_shutter_time[0];
			if(ioctl(amba_img_flow_info.fd_iav, IAV_IOC_VIN_SET_SHUTTER, &vsrc_shutter) < 0){
				perror("IAV_IOC_VIN_SET_SHUTTER");
				rval = -1;
				break;
			}
		}
		IFA_INFO("The actual result %s Shutter Time(due to precision and min_max limit): \n",
			(expo_num > MIN_HDR_EXPOSURE_NUM) ? "HDR" : "Linear");
		for(i = 0; i < expo_num; i++){
			printf(" Id[%d]\t 1/%d sec.\n", i, DIV_ROUND(512000000, p_shutter_time[i]));
		}
	}while(0);

	return rval;
}

/****************************************************
 *	Sensor gain Settings
 ****************************************************/
int imgflow_get_sensor_agc(int *p_gain_db, int chan_id)
{
	int rval = 0, i;
	img_gen_chan_pkg_t *img_flow_chan_s = &amba_img_flow_info.flow_chan_pkg[chan_id];
	u32 gain_step = img_flow_chan_s->vin_aaa_info.agc_step;
	int exposure_num = img_flow_chan_s->img_cfg.expo_num;
	hdr_sensor_gp_t sht_agc_gp;
	struct vindev_agc vsrc_agc = {0};
	do{
		if(p_gain_db == NULL){
			IFA_ERROR("the input of imgflow_get_sensor_agc have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(exposure_num > MIN_HDR_EXPOSURE_NUM){//hdr
			if(img_get_hdr_sensor_agc_group(amba_img_flow_info.fd_iav, &sht_agc_gp.agc_gp, chan_id) < 0){
				IFA_ERROR("img_get_hdr_sensor_agc_group\n");
				rval = -1;
				break;
			}
			for(i = 0; i < exposure_num; i++){
				p_gain_db[i] = sht_agc_gp.agc_gp.gain_info[i] * gain_step;//index2db
			}
		}else{
			vsrc_agc.vsrc_id = img_flow_chan_s->img_cfg.vsrc_id;
			vsrc_agc.vsrc_ctx = img_flow_chan_s->vsrc_ctx;
			if(ioctl(amba_img_flow_info.fd_iav, IAV_IOC_VIN_GET_AGC, &vsrc_agc) < 0){
				perror("IAV_IOC_VIN_GET_AGC error");
				rval = -1;
				break;
			}
			p_gain_db[0] = vsrc_agc.agc;
		}
	}while(0);

	return rval;
}
int imgflow_set_sensor_agc(int *p_gain_db, int chan_id)
{
	int rval = 0, i;
	img_gen_chan_pkg_t *img_flow_chan_s = &amba_img_flow_info.flow_chan_pkg[chan_id];
	int expo_num = img_flow_chan_s->img_cfg.expo_num;
	u32 gain_step = img_flow_chan_s->vin_aaa_info.agc_step;
	hdr_sensor_gp_t sht_agc_gp;
	struct vindev_agc vsrc_agc = {0};
	do{
		if(p_gain_db == NULL){
			IFA_ERROR("the input of imgflow_set_sensor_agc have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(expo_num > MIN_HDR_EXPOSURE_NUM){//hdr
			for(i = 0; i < expo_num; i++){
				p_gain_db[i] = DIV_ROUND(p_gain_db[i], gain_step);//db2index
			}
			if(img_get_hdr_sensor_shutter_group(amba_img_flow_info.fd_iav, &sht_agc_gp.shutter_gp, chan_id) < 0){
				IFA_ERROR("img_get_hdr_sensor_shutter_group\n");
				rval = -1;
				break;
			}
			memcpy(&sht_agc_gp.agc_gp, p_gain_db, expo_num*sizeof(u32));
			sht_agc_gp.expo_num = expo_num;
			if(img_set_hdr_sensor_shutter_agc_group(amba_img_flow_info.fd_iav, &sht_agc_gp, chan_id) < 0){
				IFA_ERROR("img_set_hdr_sensor_shutter_agc_group\n");
				rval = -1;
				break;
			}
		}else{
			vsrc_agc.vsrc_id = img_flow_chan_s->img_cfg.vsrc_id;
			vsrc_agc.vsrc_ctx = img_flow_chan_s->vsrc_ctx;
			vsrc_agc.agc = p_gain_db[0];
			if(ioctl(amba_img_flow_info.fd_iav, IAV_IOC_VIN_SET_AGC, &vsrc_agc) < 0){
				perror("IAV_IOC_VIN_SET_AGC");
				rval = -1;
				break;
			}
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Luma value Settings
 ****************************************************/
int imgflow_get_cfa_luma(u16 *p_cfa_luma, int chan_id)
{
	int rval = 0;
	u16 luma_cfa[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(p_cfa_luma == NULL){
			IFA_ERROR("the input of imgflow_get_cfa_luma have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_ae_cfa_luma(luma_cfa) < 0){
			IFA_ERROR("img_get_ae_cfa_luma\n");
			rval = -1;
			break;
		}
		*p_cfa_luma = luma_cfa[chan_id];
	}while(0);

	return rval;
}
int imgflow_get_rgb_luma(u16 *p_rgb_luma, int chan_id)
{
	int rval = 0;
	u16 luma_rgb[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(p_rgb_luma == NULL){
			IFA_ERROR("the input of imgflow_get_rgb_luma have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_ae_rgb_luma(luma_rgb) < 0){
			IFA_ERROR("img_get_ae_cfa_luma\n");
			rval = -1;
			break;
		}
		*p_rgb_luma = luma_rgb[chan_id];
	}while(0);

	return rval;
}
/****************************************************
 *	Metering config Settings
 ****************************************************/
int imgflow_get_ae_meter_config(ae_meter_config_t *p_metering_config, int chan_id)
{
	int rval = 0;
	ae_config_t ae_config;
	do{
		if(p_metering_config == NULL){
			IFA_ERROR("the input of flow_get_ae_metering_mode have NULL poninter\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		ae_config_dump(&ae_config, chan_id);
		memcpy(p_metering_config, &ae_config.api_ae_stuff.ae_meter_cfg, sizeof(ae_meter_config_t));
	}while(0);

	return rval;
}
int imgflow_set_ae_meter_config(ae_meter_config_t *p_metering_config, int chan_id)
{
	int rval = 0, i;
	ae_meter_config_t metering[IMG_MAX_VIN_CHANNEL_NUM] = {0};
	ae_config_t ae_config;
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(p_metering_config == NULL){
			IFA_ERROR("the input of imgflow_set_ae_meter_config have NULL poninter\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		for(i = 0; i < chan_num; i++){
			ae_config_dump(&ae_config, i);
			memcpy(&metering[i], &ae_config.api_ae_stuff.ae_meter_cfg, sizeof(ae_meter_config_t));
		}
		memcpy(&metering[chan_id], p_metering_config, sizeof(ae_meter_config_t));
		if(img_set_ae_meter_config(metering, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_ae_meter_config\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Exposure speed Settings
 ****************************************************/
int imgflow_get_ae_speed(u8 *p_speed, int chan_id)
{
	int rval = 0;
	ae_config_t ae_config;
	do{
		if(p_speed == NULL){
			IFA_ERROR("the input of imgflow_get_ae_speed have NULL pointer\n");
			return -1;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		ae_config_dump(&ae_config, chan_id);
		*p_speed = ae_config.api_ae_stuff.ae_speed_level;
	}while(0);

	return rval;
}
int imgflow_set_ae_speed(s8 speed, int chan_id)
{
	int rval = 0, i;
	u8 speed_levels[IMG_MAX_VIN_CHANNEL_NUM];
	ae_config_t ae_config;
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(speed < IF_AE_SPEED_LEVEL_MIN || speed > IF_AE_SPEED_LEVEL_MAX){
			IFA_INFO("The value[%d] is invalid\n", speed);
			IFA_INFO("Please input the valid value, the range of ae_speed is [%d, %d]\n",
				IF_AE_SPEED_LEVEL_MIN, IF_AE_SPEED_LEVEL_MAX);
			break;
		}
		for(i = 0; i < chan_num; i++){
			ae_config_dump(&ae_config, i);
			speed_levels[i] = ae_config.api_ae_stuff.ae_speed_level;
		}
		speed_levels[chan_id] = speed;
		if(img_set_ae_speed(speed_levels, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_ae_speed\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Exposure auto_knee Settings
 ****************************************************/
int imgflow_get_ae_auto_knee(u8 *p_knee, int chan_id)
{
	int rval = 0;
	ae_config_t ae_config;
	do{
		if(p_knee == NULL){
			IFA_ERROR("the input of imgflow_get_ae_auto_knee have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		ae_config_dump(&ae_config, chan_id);
		*p_knee = ae_config.api_ae_stuff.ae_auto_knee;
	}while(0);

	return rval;
}
int imgflow_set_ae_auto_knee(int knee, int chan_id)
{
	int rval = 0, i;
	u8 auto_knee[IMG_MAX_VIN_CHANNEL_NUM];
	ae_config_t ae_config;
	int chan_num = amba_img_flow_info.chan_num;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(knee < IF_AE_AUTO_KNEE_MIN || knee > IF_AE_AUTO_KNEE_MAX){
			IFA_INFO("The value[%d] is invalid\n", knee);
			IFA_INFO("Please input the valid value, the range of ae_auto_knee is [%d, %d]\n",
				IF_AE_AUTO_KNEE_MIN, IF_AE_AUTO_KNEE_MAX);
			break;
		}
		for(i = 0; i < chan_num; i++){
			ae_config_dump(&ae_config, i);
			auto_knee[i] = ae_config.api_ae_stuff.ae_auto_knee;
		}
		auto_knee[chan_id] = knee;
		if(img_set_ae_auto_knee(auto_knee, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
			IFA_ERROR("img_set_ae_auto_knee\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	AE target Getting
 ****************************************************/
int imgflow_get_ae_target(u16 *p_ae_target, int chan_id)
{
	int rval = 0;
	u16 target[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(p_ae_target == NULL){
			IFA_ERROR("the input of imgflow_get_ae_target have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_get_ae_target(target) < 0){
			IFA_ERROR("img_get_ae_target\n");
			rval = -1;
			break;
		}
		*p_ae_target = target[chan_id];
	}while(0);

	return rval;
}
/****************************************************
 *	AE lines Setting
 ****************************************************/
int imgflow_set_ae_line_config(img_gen_ae_line_param *p_ae_line_param, int chan_id)
{
	int rval = 0;
	do{
		if(p_ae_line_param == NULL){
			IFA_ERROR("the input of imgflow_set_ae_line_param is NULL\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(set_ae_line(p_ae_line_param, chan_id) < 0){
			IFA_ERROR("set_ae_line\n");
			rval = -1;
			break;
		}
		if(set_current_ae_line_param(p_ae_line_param, chan_id) < 0){
			IFA_ERROR("set_current_ae_line_param\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
int imgflow_get_ae_line_from_aeb_config(img_gen_ae_line_param *p_ae_line_param, int chan_id)
{
	int rval = 0;
	img_gen_ae_line_param ae_line_param[IMG_MAX_VIN_CHANNEL_NUM];
	do{
		if(p_ae_line_param == NULL){
			IFA_ERROR("the input of imgflow_get_ae_line_from_aeb_config is NULL\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(get_aeb_ae_line_param(&ae_line_param[chan_id], chan_id) < 0){
			IFA_ERROR("get_aeb_ae_line_param\n");
			rval = -1;
			break;
		}
		memcpy(p_ae_line_param, &ae_line_param[chan_id], sizeof(img_gen_ae_line_param));
	}while(0);

	return rval;
}
int imgflow_get_ae_line_config(img_gen_ae_line_param *p_ae_line_param, int chan_id)
{
	int rval = 0;
	img_gen_ae_line_param ae_line_param;
	line_t *line = NULL;
	u32 i, line_num = 0, line_belt = 0;

	do{
		if(p_ae_line_param == NULL){
			IFA_ERROR("the input of imgflow_get_ae_line_param is NULL\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(get_current_ae_line_param(&ae_line_param, chan_id) < 0){
			IFA_ERROR("get_current_ae_line_param\n");
			rval = -1;
			break;
		}
		memcpy(p_ae_line_param, &ae_line_param, sizeof(img_gen_ae_line_param));
		line_num = p_ae_line_param->ae_lines.ae_line_info[0].line_num;
		line_belt = p_ae_line_param->ae_lines.ae_line_info[0].line_belt;

		IFA_INFO("line_num=%d\n", line_num);
		IFA_INFO("line_belt=%d\n", line_belt);

		for(i = 0; i < line_num; i++){
			line = &p_ae_line_param->ae_lines.ae_line_info[0].lines[i];
			int sht_start = 512000000/line->start.factor[0];
			if(sht_start > 0){
				IFA_INFO("1/%d[s] %d[db] %d --> 1/%d[s] %d[db] %d\n",
					DIV_CLOSEST(512000000, line->start.factor[0]), line->start.factor[1], line->start.factor[2],
					DIV_CLOSEST(512000000, line->end.factor[0]), line->end.factor[1], line->end.factor[2]);
			}else{
				IFA_INFO("%d[s] %d[db] %d --> %d[s] %d[db] %d\n",
					line->start.factor[0]/512000000, line->start.factor[1], line->start.factor[2],
					line->end.factor[0]/512000000, line->end.factor[1], line->end.factor[2]);
			}
		}
	}while(0);

	return rval;
}
/****************************************************
 *	AE sensor gain min/max Setting
 ****************************************************/
int imgflow_get_sensor_agc_min(int *p_agc_min, int chan_id)
{
	int rval = 0;
	img_gen_ae_line_param current_ae_line_param;
	do{
		if(p_agc_min == NULL){
			IFA_ERROR("the input of imgflow_get_sensor_agc_min have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(imgflow_get_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		*p_agc_min = current_ae_line_param.sensor_gain_min;
	}while(0);

	return rval;
}
int imgflow_set_sensor_agc_min(int agc_min, int chan_id)
{
	int rval = 0;
	img_gen_ae_line_param current_ae_line_param;
	img_gen_ae_line_param ae_line_param;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(imgflow_get_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		if(current_ae_line_param.slow_shutter_enable){
			printf("set gain_min only when slow_shutter is disabled.\n");
			break;
		}
		if(current_ae_line_param.anti_flicker_mode == 0 || current_ae_line_param.anti_flicker_mode == 1){
			printf("set gain_min only when anti-flicker is disabled.\n");
			break;
		}
		if(imgflow_get_ae_line_from_aeb_config(&ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		current_ae_line_param.sensor_gain_min = agc_min;
		memcpy(&current_ae_line_param.ae_lines, &ae_line_param.ae_lines, sizeof(ae_lines_config_t));
		if(imgflow_set_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_set_ae_line_config error\n");
			rval = -1;
		}
	}while(0);

	return rval;
}
int imgflow_get_sensor_agc_max(int *p_agc_max, int chan_id)
{
	int rval = 0;
	img_gen_ae_line_param current_ae_line_param;
	do{
		if(p_agc_max == NULL){
			IFA_ERROR("the input of imgflow_get_sensor_agc_max have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(imgflow_get_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		*p_agc_max = current_ae_line_param.sensor_gain_max;
	}while(0);

	return rval;
}
int imgflow_set_sensor_agc_max(int agc_max, int chan_id)
{
	int rval = 0;
	img_gen_ae_line_param current_ae_line_param;
	img_gen_ae_line_param ae_line_param;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(imgflow_get_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		if(current_ae_line_param.slow_shutter_enable){
			printf("set gain_min only when slow_shutter is disabled.\n");
			break;
		}
		if(current_ae_line_param.anti_flicker_mode == 0 || current_ae_line_param.anti_flicker_mode == 1){
			printf("set gain_min only when anti-flicker is disabled.\n");
			break;
		}
		if(imgflow_get_ae_line_from_aeb_config(&ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		current_ae_line_param.sensor_gain_max = agc_max;
		memcpy(&current_ae_line_param.ae_lines, &ae_line_param.ae_lines, sizeof(ae_lines_config_t));
		if(imgflow_set_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_set_ae_line_config error\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	AE shutter time min/max Setting
 ****************************************************/
int imgflow_get_sensor_shutter_min(int *p_shutter_min, int chan_id)//format: 1/shutter_time
{
	int rval = 0;
	img_gen_ae_line_param current_ae_line_param;
	do{
		if(p_shutter_min == NULL){
			IFA_ERROR("the input of imgflow_get_sensor_shutter_min have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(imgflow_get_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		*p_shutter_min = DIV_CLOSEST(512000000, current_ae_line_param.shutter_time_min);
	}while(0);

	return rval;
}
int imgflow_set_sensor_shutter_min(int shutter_min, int chan_id)//format: 1/shutter_time
{
	int rval = 0;
	img_gen_ae_line_param current_ae_line_param;
	img_gen_ae_line_param ae_line_param;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(imgflow_get_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		if(current_ae_line_param.slow_shutter_enable){
			printf("set gain_min only when slow_shutter is disabled.\n");
			break;
		}
		if(current_ae_line_param.anti_flicker_mode == 0 || current_ae_line_param.anti_flicker_mode == 1){
			printf("set gain_min only when anti-flicker is disabled.\n");
			break;
		}
		if(imgflow_get_ae_line_from_aeb_config(&ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		current_ae_line_param.shutter_time_min = DIV_CLOSEST(512000000, shutter_min);
		memcpy(&current_ae_line_param.ae_lines, &ae_line_param.ae_lines, sizeof(ae_lines_config_t));
		if(imgflow_set_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_set_ae_line_config error\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
int imgflow_get_sensor_shutter_max(int *p_shutter_max, int chan_id)//format: 1/shutter_time
{
	int rval = 0;
	img_gen_ae_line_param current_ae_line_param;
	do{
		if(p_shutter_max == NULL){
			IFA_ERROR("the input of imgflow_get_sensor_shutter_max have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(imgflow_get_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		*p_shutter_max = DIV_CLOSEST(512000000, current_ae_line_param.shutter_time_max);
	}while(0);

	return rval;
}
int imgflow_set_sensor_shutter_max(int shutter_max, int chan_id)//format: 1/shutter_time
{
	int rval = 0;
	img_gen_ae_line_param current_ae_line_param;
	img_gen_ae_line_param ae_line_param;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(imgflow_get_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		if(current_ae_line_param.slow_shutter_enable){
			printf("set gain_min only when slow_shutter is disabled.\n");
			break;
		}
		if(current_ae_line_param.anti_flicker_mode == 0 || current_ae_line_param.anti_flicker_mode == 1){
			printf("set gain_min only when anti-flicker is disabled.\n");
			break;
		}
		if(imgflow_get_ae_line_from_aeb_config(&ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_get_ae_line_config error\n");
			rval = -1;
			break;
		}
		current_ae_line_param.shutter_time_max = DIV_CLOSEST(512000000, shutter_max);
		memcpy(&current_ae_line_param.ae_lines, &ae_line_param.ae_lines, sizeof(ae_lines_config_t));
		if(imgflow_set_ae_line_config(&current_ae_line_param, chan_id) < 0){
			IFA_ERROR("imgflow_set_ae_line_config error\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	IR proc status Setting
 ****************************************************/
int imgflow_set_ir_proc_status(u8 status, int chan_id)
{
	int rval = 0;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_set_ir_proc_status(status, chan_id) < 0){
			IFA_ERROR("img_set_ir_proc_status\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	IR proc threshold Setting
 ****************************************************/
int imgflow_set_ir_proc_threshold(int day2night_threshold, int night2day_threshold, int chan_id)
{
	int rval = 0;
	do{
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(adj_set_ir_proc_threshold(day2night_threshold, night2day_threshold, chan_id) < 0){
			IFA_ERROR("adj_set_ir_proc_threshold\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	Dynamic load adj parameter Setting
 ****************************************************/
int imgflow_dynamic_load_adj_param(adj_isp_param_t *p_adj_isp, int chan_id)
{
	int rval = 0;
	do{
		if(p_adj_isp == NULL){
			IFA_ERROR("the input of imgflow_dynamic_load_adj_param have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		if(img_dynamic_load_containers(p_adj_isp, chan_id) < 0){
			IFA_ERROR("img_dynamic_load_containers\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}
/****************************************************
 *	3A output Getting
 ****************************************************/
int imgflow_get_aaa_output(aaa_output_t *p_aaa_output, int chan_id)
{
	int rval = 0;
	do{
		if(p_aaa_output == NULL){
			IFA_ERROR("the input of imgflow_get_aaa_output have NULL pointer\n");
			rval = -1;
			break;
		}
		if(check_chan_index(chan_id) < 0){
			rval = -1;
			break;
		}
		aeb_output_dump(p_aaa_output, chan_id);
	}while(0);

	return rval;
}

int imgflow_register_custom_aeflow_func(ae_flow_func_t* custom_ae_flow_func, int vin_index)
{
	return img_register_custom_aeflow_func(custom_ae_flow_func, vin_index);
}

u32 imgflow_calc_ai_metering_luma_stat(void* thisp, chan_aaa_stats_t* p_aaa_data,
	u32 dsp_pts, float start_x, float start_y, float end_x, float end_y)
{
	thisp = thisp;
	p_aaa_data = p_aaa_data;
	dsp_pts = dsp_pts;
	start_x = start_x;
	start_y = start_y;
	end_x = end_x;
	end_y = end_y;
	return 0;
}

int imgflow_nn_set_loglevel(int level)
{
	img_gen_dl_nnctrl_set_loglevel(level);
	return 0;
}

int imgflow_nn_get_loglevel(void)
{
	img_gen_dl_nnctrl_get_loglevel();
	return 0;
}

int imgflow_set_calibration_data(img_wb_calib_stuff_t *p_wb_calib_stuff, int chan_id)
{
	int rval = 0;

	do {
		if (p_wb_calib_stuff == NULL) {
			IFA_ERROR("The input of %s has NULL pointer!\n", __func__);
			rval = -1;
			break;
		}
		rval = img_set_pre_awb_calib_data(amba_img_flow_info.fd_iav, p_wb_calib_stuff, chan_id);
	} while(0);

	return rval;
}

int imgflow_get_vsrc_id(int chan_id, int *vsrc_id)
{
	int rval = 0;

	do {
		if (vsrc_id == NULL) {
			IFA_ERROR("Invalid pointer!\n");
			rval = -1;
			break;
		}
		rval = img_get_vsrc_id(chan_id, vsrc_id);
	} while(0);

	return rval;
}

int imgflow_set_vsrc_id(int chan_id, int vsrc_id)
{
	int rval = 0;
	img_config_info_t img_config[IMG_MAX_VIN_CHANNEL_NUM] = {0};

	do {
		if (chan_id < IMG_MAX_VIN_CHANNEL_NUM) {
			if (get_img_config(img_config) < 0) {
				printf("Failed to img config!\n");
				rval = -1;
				break;
			}
			img_config[chan_id].vsrc_id = vsrc_id;
			rval = img_update_channel_vsrc_map(chan_id, img_config);
		} else {
			IFA_ERROR("Unsuported chan id[%d].\n", chan_id);
			rval = -1;
		}

	} while(0);

	return rval;
}

int imgflow_save_lua_file(const char *p_lua_file)
{
	int rval = 0;
	awb_config_t awb_cfg;
	ae_config_t ae_cfg;
	api_adj_stuff_t adj_cfg;
	int chan_num = amba_img_flow_info.chan_num;
	FILE* file_out = NULL;
	file_out = fopen(p_lua_file,"w");
	if(file_out == NULL){
		IFA_ERROR("open lua file(%s) error, output to console\n",p_lua_file);
		return -1;
	}

	write_lua_header(file_out);

	for(int chan_id = 0; chan_id < chan_num; chan_id++ )
	{
		do{
			if(check_chan_index(chan_id) < 0){
				rval = -1;
				break;
			}
			awb_config_dump(&awb_cfg, chan_id);
			ae_config_dump(&ae_cfg, chan_id);
			if(adj_api_config_dump(&adj_cfg, chan_id) < 0){
				IFA_ERROR("adj_api_config_dump\n");
				rval = -1;
				break;
			}

			if(write_algo_config_to_lua(file_out, &ae_cfg, &awb_cfg, &adj_cfg, chan_id) < 0){
				IFA_ERROR("write_algo_config_to_lua\n");
				rval = -1;
				break;
			}
		}while(0);
	}
	if(file_out){
		fclose(file_out);
		file_out=NULL;
	}

	return rval;
}
/*
 *	Example for getting 3a statistics data
 */
extern int get_statis_zero_copy;

extern int img_get_lastest_aaa_stats(int fd_iav,struct img_statistics* p_aaa_data);
extern int parse_aaa_data(struct img_statistics* p_data,img_config_info_t* p_img_cfg,
				multi_vin_chan_aaa_stats_t* p_mv_chan_aaa_stats);
// extern int img_get_lastest_aaa_stats_ex(int fd_iav,struct img_statistics_ex* p_aaa_data);
// extern int parse_aaa_data_ex(struct img_statistics_ex* p_data,img_config_info_t* p_img_cfg,
// 				multi_vin_chan_aaa_stats_t* p_mv_chan_aaa_stats);
extern int img_get_aaa_stats_mmap(int fd_iav,struct img_statistics_map* p_aaa_data);
extern int parse_aaa_data_mmap(struct img_statistics_map* p_data_mmap,img_config_info_t* p_img_cfg,
				multi_vin_chan_aaa_stats_t* p_mv_chan_aaa_stats);

static struct img_statistics cus_g_aaa_stats_data_ex;
static struct img_statistics_map cus_g_aaa_stats_data_ex_map;
// static struct img_statistics_ex cus_g_aaa_stats_data_ex1;
static multi_vin_chan_aaa_stats_t cus_mv_chan_aaa_stats_ex;
static img_stats_data_t cus_g_stats_ex;
static img_stats_data_mmap_t cus_g_stats_ex_mmap;
static img_config_info_t cus_img_cfg[IMG_MAX_VIN_CHANNEL_NUM] = {{ISP_PIPELINE_LISO},};

static void cus_prepare_to_get_stats(struct img_statistics* p_stat,img_stats_data_t* p_img_aaa_stats_data)
{
    memset(p_stat, 0, sizeof(struct img_statistics));
    memset(p_img_aaa_stats_data, 0, sizeof(img_stats_data_t));

    p_stat->cfa_statis= (void*)p_img_aaa_stats_data->cfa_stat;
    p_stat->rgb_statis = (void*)p_img_aaa_stats_data->rgb_stat;
    p_stat->vin_statis = (void*)p_img_aaa_stats_data->vin_stat;
    p_stat->sensor_statis = (void*)p_img_aaa_stats_data->sensor_hist_stat;/*sensor embedded statistics */

    p_stat->cfa_data_valid = p_img_aaa_stats_data->cfa_stat_valid;
    p_stat->rgb_data_valid = p_img_aaa_stats_data->rgb_stat_valid;
    p_stat->vin_data_valid = p_img_aaa_stats_data->vin_stat_valid;
    p_stat->sensor_data_valid =p_img_aaa_stats_data->sensor_hist_valid;
}
static int cus_prepare_to_get_latest_stats(struct img_statistics* p_stat,img_stats_data_t* p_img_aaa_stats_data)
{
	memset(p_stat, 0, sizeof(struct img_statistics));
	memset(p_img_aaa_stats_data, 0, sizeof(img_stats_data_t));
	/* set to 1 to enable querying extra raw data */
	memset(p_img_aaa_stats_data->query_extra_raw, 0, sizeof(p_img_aaa_stats_data->query_extra_raw));
	// p_stat->query_extra_raw = p_img_aaa_stats_data->query_extra_raw;

	p_stat->cfa_statis= (void*)p_img_aaa_stats_data->cfa_stat;
	p_stat->rgb_statis = (void*)p_img_aaa_stats_data->rgb_stat;
	p_stat->vin_statis = (void*)p_img_aaa_stats_data->vin_stat;
	p_stat->sensor_statis = (void*)p_img_aaa_stats_data->sensor_hist_stat;/*sensor embedded statistics */
	// p_stat->extra_raw = (void*)p_img_aaa_stats_data->extra_raw;

	p_stat->cfa_data_valid = p_img_aaa_stats_data->cfa_stat_valid;
	p_stat->rgb_data_valid = p_img_aaa_stats_data->rgb_stat_valid;
	p_stat->vin_data_valid = p_img_aaa_stats_data->vin_stat_valid;
	p_stat->sensor_data_valid =p_img_aaa_stats_data->sensor_hist_valid;
	// p_stat->extra_raw_valid = p_img_aaa_stats_data->extra_raw_valid;
	p_stat->statis_pts_to_skip =p_img_aaa_stats_data->pre_stats_pts;

	return 0;
}
static void cus_prepare_to_get_stats_mmap( struct img_statistics_map* p_stat,img_stats_data_mmap_t* p_img_aaa_stats_data)
{
	//prepare buffer for stats offset
	memset(p_stat, 0, sizeof(struct img_statistics_map));
	memset(p_img_aaa_stats_data, 0, sizeof(img_stats_data_mmap_t));

	p_stat->rgb_statis_offset = p_img_aaa_stats_data->rgb_stat_mmap;
	p_stat->cfa_statis_offset = p_img_aaa_stats_data->cfa_stat_mmap;
	p_stat->vin_statis_offset = p_img_aaa_stats_data->vin_stat_mmap;

	p_stat->sensor_statis = (void*)p_img_aaa_stats_data->sensor_hist_stat;

	p_stat->rgb_data_valid = p_img_aaa_stats_data->rgb_stat_valid;
	p_stat->cfa_data_valid = p_img_aaa_stats_data->cfa_stat_valid;
	p_stat->vin_data_valid = p_img_aaa_stats_data->vin_stat_valid;
	p_stat->sensor_data_valid = p_img_aaa_stats_data->sensor_hist_valid;

	//p_stat->resend_all_cfg = is_img_soft_reset;
	//end prepare
}

static int AWB_data_changeGain(awb_data_t *pAwb_data, u16 tile_num_col, u16 tile_num_row, u8 current_chan_id, u8 change_AWB_gain_enable)
{
	u32 i, j, sum_r, sum_g, sum_b;
	u32 sum_roi_r, sum_roi_g, sum_roi_b, i_lowerbound, i_upperbound, j_rightbound, j_leftbound;
	wb_gain_t wb_gain;
	aaa_output_t aaa_output = {0};

	sum_r = sum_g = sum_b = sum_roi_r = sum_roi_g = sum_roi_b = 0;

	printf("== AWB CFA = [%dx%d] = [R : G : B]\n", tile_num_col, tile_num_row);//32x32

	i_lowerbound = 9;
	i_upperbound = 20;	
	j_leftbound = 21;
	j_rightbound = 24;

	printf("== AWB ROI = [%d-%d],[%d-%d]\n", i_lowerbound, i_upperbound, j_leftbound, j_rightbound);

	for (i = 0; i < tile_num_row; ++i) {
		for (j = 0; j< tile_num_col; ++j) {
			sum_r += pAwb_data[i * tile_num_col + j].r_sum;
			sum_g += pAwb_data[i * tile_num_col + j].g_sum;
			sum_b += pAwb_data[i * tile_num_col + j].b_sum;
			if ((i > i_lowerbound) && (i < i_upperbound) && (j > j_leftbound) && (j < j_rightbound))
			{
				/*printf("  (%d,%d)%5d:%5d:%5d  ",  i, j,
					pAwb_data[i * tile_num_col + j].r_sum,
					pAwb_data[i * tile_num_col + j].g_sum,
					pAwb_data[i * tile_num_col + j].b_sum);	*/
				sum_roi_r += pAwb_data[i * tile_num_col + j].r_sum;
				sum_roi_g += pAwb_data[i * tile_num_col + j].g_sum;
				sum_roi_b += pAwb_data[i * tile_num_col + j].b_sum;
			}
		}
	}
	//printf("== AWB  CFA Total value == [R : G : B] -> [%d : %d : %d].\n",
	//	sum_r, sum_g, sum_b);
	//printf("== AWB ROI CFA Total value == [R : G : B] -> [%d : %d : %d].\n",
	//	sum_roi_r, sum_roi_g, sum_roi_b);

	sum_r = ((unsigned long)sum_r << 10) / sum_g;
	sum_b = ((unsigned long)sum_b << 10) / sum_g;
	printf("== AWB = Normalized to 1024 [%d : 1024 : %d].\n", sum_r, sum_b);
	
	sum_roi_r = ((unsigned long)sum_roi_r << 10) / sum_roi_g;
	sum_roi_b = ((unsigned long)sum_roi_b << 10) / sum_roi_g;
	printf("== ROI AWB = Normalized to 1024, ROI:[%d:1024:%d].\n", sum_roi_r, sum_roi_b);
	
	if(imgflow_get_aaa_output(&aaa_output, current_chan_id) < 0){
		printf("imgflow_get_aaa_output error\n");
		return -1;
	}
	printf("\nCurrent r_gain=%d,g_gain=%d,b_gain=%d\n", aaa_output.awb_output.video_wb_gain.r_gain,
		aaa_output.awb_output.video_wb_gain.g_gain, aaa_output.awb_output.video_wb_gain.b_gain);

	if(change_AWB_gain_enable){
		wb_gain.r_gain = (unsigned long)1024*1024/sum_roi_r;
		if (wb_gain.r_gain>4096){wb_gain.r_gain = 4096;}
		if (wb_gain.r_gain<256){wb_gain.r_gain = 256;}

		wb_gain.g_gain = 1024;
		wb_gain.b_gain = (unsigned long)1024*1024/sum_roi_b;
		if (wb_gain.b_gain>4096){wb_gain.b_gain = 4096;}
		if (wb_gain.b_gain<256){wb_gain.b_gain = 256;}


		printf("\nSet WB manual gain based on ROI AWB statistics: %d, %d, %d\n",
				wb_gain.r_gain, wb_gain.g_gain, wb_gain.b_gain);

		printf("Enter normal method:custom mode \n");
		if(imgflow_set_awb_method(AWB_NORMAL, current_chan_id) < 0){
			printf("imgflow_set_awb_method error!\n");
            return -1;
        }
        if (imgflow_set_awb_mode(WB_CUSTOM, current_chan_id) < 0) {
			printf("imgflow_set_awb_mode error!\n");
            return -1;
        }
        if(imgflow_set_awb_custom_gain(wb_gain, current_chan_id) < 0){
			printf("imgflow_set_awb_custom_gain error!\n");
			return -1;
        }
	}

	return 0;
}

static int display_AWB_data(awb_data_t *pAwb_data, u16 tile_num_col, u16 tile_num_row)
{
	u32 i, j, sum_r, sum_g, sum_b;
	u32 sum_roi_r, sum_roi_g, sum_roi_b, i_lowerbound, i_upperbound, j_rightbound, j_leftbound;

	sum_r = sum_g = sum_b = sum_roi_r = sum_roi_g = sum_roi_b = 0;

	printf("== AWB CFA = [%dx%d] = [R : G : B]\n", tile_num_col, tile_num_row);//32x32

	i_lowerbound = 20;
	i_upperbound = 23;	
	j_leftbound = 20;
	j_rightbound = 23;

	for (i = 0; i < tile_num_row; ++i) {
		for (j = 0; j< tile_num_col; ++j) {
			sum_r += pAwb_data[i * tile_num_col + j].r_sum;
			sum_g += pAwb_data[i * tile_num_col + j].g_sum;
			sum_b += pAwb_data[i * tile_num_col + j].b_sum;
			if ((i > i_lowerbound) && (i < i_upperbound) && (j > j_leftbound) && (j < j_rightbound))
			{
				/*printf("  (%d,%d)%5d:%5d:%5d  ",  i, j,
					pAwb_data[i * tile_num_col + j].r_sum,
					pAwb_data[i * tile_num_col + j].g_sum,
					pAwb_data[i * tile_num_col + j].b_sum);	*/
				sum_roi_r += pAwb_data[i * tile_num_col + j].r_sum;
				sum_roi_g += pAwb_data[i * tile_num_col + j].g_sum;
				sum_roi_b += pAwb_data[i * tile_num_col + j].b_sum;
			}
		}
	}
	printf("== AWB  CFA Total value == [R : G : B] -> [%d : %d : %d].\n",
		sum_r, sum_g, sum_b);
	printf("== AWB  ROI CFA Total value == [R : G : B] -> [%d : %d : %d].\n",
		sum_roi_r, sum_roi_g, sum_roi_b);

	sum_r = ((unsigned long)sum_r << 10) / sum_g;
	sum_b = ((unsigned long)sum_b << 10) / sum_g;
	sum_roi_r = ((unsigned long)sum_roi_r << 10) / sum_roi_g;
	sum_roi_b = ((unsigned long)sum_roi_b << 10) / sum_roi_g;
	printf("== AWB = Normalized to 1024 [%d : 1024 : %d],ROI:[%d:1024:%d].\n",
		sum_r, sum_b, sum_roi_r, sum_roi_b);

	return 0;
}
static int AE_data_changeTarget(ae_data_t *pAe_data, u16 tile_num_col, u16 tile_num_row, int chan_id, u8 change_AE_target_enable)
{
	int i, j, ae_count, ae_thresh, ae_sum, value;

	ae_count = 0;
	ae_thresh = 1000;
	ae_sum = 0;

	//printf("***AE_data_changeTarget***\n");

	//printf("== AE = [%dx%d] ==\n", tile_num_col, tile_num_row);
	//for (i = 0; i < tile_num_row; ++i) {
	//	for (j = 0; j< tile_num_col; ++j) {
			//printf("  (%d,%d)%5d  ",  i, j, pAe_data[i * tile_num_col + j].lin_y);
	//		ae_sum += pAe_data[i * tile_num_col + j].lin_y;
	//	}
		//printf("\n");
	//}

	printf("  (%d,%d)%5d  ",  5, 6, pAe_data[5 * tile_num_col + 6].lin_y);
	printf("  (%d,%d)%5d  ",  5, 7, pAe_data[5 * tile_num_col + 7].lin_y);
	printf("  (%d,%d)%5d  ",  6, 6, pAe_data[6 * tile_num_col + 6].lin_y);
	printf("  (%d,%d)%5d  ",  6, 7, pAe_data[6 * tile_num_col + 7].lin_y);

	if(pAe_data[5 * tile_num_col + 6].lin_y <= ae_thresh){
		//printf("  (%d,%d)%5d  ",  5, 6, pAe_data[5 * tile_num_col + 6].lin_y);
		ae_count++;
	}
	if(pAe_data[5 * tile_num_col + 7].lin_y <= ae_thresh){
		//printf("  (%d,%d)%5d  ",  5, 7, pAe_data[5 * tile_num_col + 7].lin_y);
		ae_count++;
	}
	if(pAe_data[6 * tile_num_col + 6].lin_y <= ae_thresh){
		//printf("  (%d,%d)%5d  ",  6, 6, pAe_data[6 * tile_num_col + 6].lin_y);
		ae_count++;
	}
	if(pAe_data[6 * tile_num_col + 7].lin_y <= ae_thresh){
		//printf("  (%d,%d)%5d  ",  6, 7, pAe_data[6 * tile_num_col + 7].lin_y);
		ae_count++;
	}
	//if(ae_count > 0){
	printf("\n");
	//}	
	
	if(ae_count == 4 && change_AE_target_enable){
		//ae_target_ratio change to 3072
		if(imgflow_get_ae_target_ratio(&value, chan_id)){
				printf("imgflow_get_ae_target_ratio error!\n");
				return -1;
		}
		if(value == 1024)
		{
			printf("*****\n Statistic < %d, Too dark, change ae target ratio[256,4096]: %d to 3072\n*****\n", ae_thresh, value);
			if (imgflow_set_ae_target_ratio(3072, chan_id) < 0) {
				printf("imgflow_set_ae_target_ratio error!\n");
				return -1;
			}
		}
	}
	return 0;
}
static int display_AE_data(ae_data_t *pAe_data, u16 tile_num_col, u16 tile_num_row)
{
	int i, j, ae_sum;

	ae_sum = 0;

	printf("***display AE data***\n");

	printf("== AE = [%dx%d] ==\n", tile_num_col, tile_num_row);
	for (i = 0; i < tile_num_row; ++i) {
		for (j = 0; j< tile_num_col; ++j) {
			printf("  (%d,%d)%5d  ",  i, j, pAe_data[i * tile_num_col + j].lin_y);
			ae_sum += pAe_data[i * tile_num_col + j].lin_y;
		}
		printf("\n");
	}
	printf("== AE = [%dx%d] == Total lum value : [%d].\n",
		tile_num_col, tile_num_row, ae_sum);

	return 0;
}

static int display_AF_data(af_stat_t * pAf_data, u16 tile_num_col, u16 tile_num_row)
{
	int i, j;
	u32 sum_fv2, sum_lum;
	u16 tmp_fv2, tmp_lum;
	sum_fv2 = 0;
	sum_lum = 0;

	printf("== AF FV2 = [%dx%d] ==\n", tile_num_col, tile_num_row);

	for (i = 0; i < tile_num_row; ++i) {
		for (j = 0; j< tile_num_col; ++j) {
			tmp_fv2 = pAf_data[i * tile_num_col + j].sum_fv2;
			printf("%6d ", tmp_fv2);
			sum_fv2 += tmp_fv2;

			tmp_lum = pAf_data[i * tile_num_col + j].sum_fy;
			sum_lum += tmp_lum;
		}
		printf("\n");
	}

	printf("== AF: FV2, Lum = [%dx%d] == Total value :%d, %d\n",
		tile_num_col, tile_num_row, sum_fv2, sum_lum);

	return 0;
}

int imgflow_get_channel_statistics_data_time(int chan_id, int times)
{
	int retv = 0;
	int fd_iav;
	struct timeval pre = {0, 0}, curr = {0, 0};
	int i = 0, j = 0;
	u64 statis_pts_to_skip_pre = 0;

	fd_iav = amba_img_flow_info.fd_iav;
	for (i = 0; i < amba_img_flow_info.chan_num; i++) {
		memcpy(&(cus_img_cfg[i]),&amba_img_flow_info.flow_chan_pkg[i].img_cfg,sizeof(img_config_info_t));
	}
#if 0
	struct iav_querydesc query_desc;
	struct iav_canvasdesc *canvas;
	cus_prepare_to_get_stats(&cus_g_aaa_stats_data_ex, &cus_g_stats_ex);
	other_channel = aaa_stats_channel ? (aaa_stats_channel - 1) : (((chan_num - aaa_stats_channel) == 1) ? 0 : (aaa_stats_channel + 1));
	for (i = 0; i < times; i++) {
		img_get_lastest_aaa_stats(fd_iav, &cus_g_aaa_stats_data_ex);
		gettimeofday(&curr, NULL);
		parse_aaa_data(&cus_g_aaa_stats_data_ex, cus_img_cfg, &cus_mv_chan_aaa_stats_ex);
		if(cus_mv_chan_aaa_stats_ex.stats_update_flag[aaa_stats_channel] == 1) {
			memset(&query_desc, 0, sizeof(query_desc));
			query_desc.qid = IAV_DESC_CANVAS;
			canvas = &query_desc.arg.canvas;
			canvas->canvas_id = aaa_stats_canvas;
			canvas->non_block_flag = aaa_stats_canvas_non_block;
			if (ioctl(fd_iav, IAV_IOC_QUERY_DESC, &query_desc) < 0) {
				perror("IAV_IOC_QUERY_DESC");
				return -1;
			}
			printf("aaa stats channel %d time: [%06ld us]. YUV cavas(buffer)%d: Seqnum[%u]. other channel %d stats update flag: [%u]\n", aaa_stats_channel, 1000000 *
						(curr.tv_sec - pre.tv_sec)	+ (curr.tv_usec - pre.tv_usec), aaa_stats_canvas, canvas->yuv.seq_num, other_channel, cus_mv_chan_aaa_stats_ex.stats_update_flag[other_channel]);
			pre = curr;
			j++;
		}
	}
#else
	cus_prepare_to_get_latest_stats(&cus_g_aaa_stats_data_ex,&cus_g_stats_ex);

	for (i = 0; i < times+1; i++) {
		cus_g_aaa_stats_data_ex.statis_pts_to_skip[chan_id] = statis_pts_to_skip_pre;
		cus_g_aaa_stats_data_ex.chan_map_in = 1 << chan_id;
		img_get_lastest_aaa_stats(fd_iav, &cus_g_aaa_stats_data_ex);
		gettimeofday(&curr, NULL);
		parse_aaa_data(&cus_g_aaa_stats_data_ex, cus_img_cfg,&cus_mv_chan_aaa_stats_ex);
		statis_pts_to_skip_pre = cus_mv_chan_aaa_stats_ex.chan_aaa_stats[chan_id].img_aaa_stats.normal_stats.tile_info.mono_pts;
		if(cus_g_aaa_stats_data_ex.cfa_data_valid[chan_id] == 1) {
		#if 0
			memset(&query_desc, 0, sizeof(query_desc));
			query_desc.qid = IAV_DESC_CANVAS;
			canvas = &query_desc.arg.canvas;
			canvas->canvas_id = aaa_stats_canvas;
			canvas->non_block_flag = aaa_stats_canvas_non_block;
			if (ioctl(fd_iav, IAV_IOC_QUERY_DESC, &query_desc) < 0) {
				perror("IAV_IOC_QUERY_DESC");
				return -1;
			}
			printf("ex aaa stats channel %d time: [%06ld us]. YUV cavas(buffer)%d: Seqnum[%u]. other channel %d rgb data valid: [%u]\n", aaa_stats_channel, 1000000 *
						(curr.tv_sec - pre.tv_sec)	+ (curr.tv_usec - pre.tv_usec), aaa_stats_canvas, canvas->yuv.seq_num, other_channel, cus_g_aaa_stats_data_ex1.rgb_data_valid[other_channel]);
		#else
			if(i != 0){
				printf("ex aaa stats channel %d time: [%06ld us].\t mono_pts = %llu\n", chan_id, 1000000 *
						(curr.tv_sec - pre.tv_sec)	+ (curr.tv_usec - pre.tv_usec), statis_pts_to_skip_pre);
			}
		#endif
			pre = curr;
			j++;
		}else{
			printf("CFA DATA INVALID\n");
		}
	}
#endif
	printf("aaa stats actual count: [%d].\n", j-1);

	return retv;
}

int imgflow_get_statistics_data(int chan_id, int times, STATISTICS_TYPE type)
{
	int retv = 0;
	img_normal_stats_t *normal_stats = NULL;
	int fd_iav;
	int i = 0;

//	printf("Get times [1~65535]:");
//	times = input_value(1, 65535);
	fd_iav = amba_img_flow_info.fd_iav;
	for (i = 0; i < amba_img_flow_info.chan_num; i++) {
		memcpy(&(cus_img_cfg[i]),&amba_img_flow_info.flow_chan_pkg[i].img_cfg,sizeof(img_config_info_t));
	}
	//get_config_info(fd_iav, &chan_num, cus_img_cfg, cus_vin_aaa_info);
	//G_mw_info.chan_num = chan_num;
	if(get_statis_zero_copy == 1){
		cus_prepare_to_get_stats_mmap(&cus_g_aaa_stats_data_ex_map, &cus_g_stats_ex_mmap);
	}else{
		cus_prepare_to_get_stats(&cus_g_aaa_stats_data_ex, &cus_g_stats_ex);
	}
	do {
		if(get_statis_zero_copy == 1){
			img_get_aaa_stats_mmap(fd_iav, &cus_g_aaa_stats_data_ex_map);
			parse_aaa_data_mmap(&cus_g_aaa_stats_data_ex_map, cus_img_cfg, &cus_mv_chan_aaa_stats_ex);
		}else{
			img_get_lastest_aaa_stats(fd_iav, &cus_g_aaa_stats_data_ex);
			parse_aaa_data(&cus_g_aaa_stats_data_ex, cus_img_cfg, &cus_mv_chan_aaa_stats_ex);
		}
		printf("\n=== Channel[%d] ===\n", chan_id);
		normal_stats = &cus_mv_chan_aaa_stats_ex.chan_aaa_stats[chan_id].img_aaa_stats.normal_stats;
		printf("current mono pts = %llu\n",normal_stats->tile_info.mono_pts);

		switch (type) {
		case STATIS_AWB:
			retv = display_AWB_data(normal_stats->awb_info,
				(normal_stats->tile_info.awb.awb_tile_num_col)+1,
				(normal_stats->tile_info.awb.awb_tile_num_row)+1);
			break;
		case STATIS_AE:
			retv = display_AE_data(normal_stats->ae_info,
				(normal_stats->tile_info.cfa_ae.ae_tile_num_col)+1,
				(normal_stats->tile_info.cfa_ae.ae_tile_num_row)+1);
			break;
		case STATIS_AF:
			retv = display_AF_data(normal_stats->af_info,
				(normal_stats->tile_info.cfa_af.af_tile_num_col)+1,
				(normal_stats->tile_info.cfa_af.af_tile_num_row)+1);
			break;
		default:
			printf("Invalid statistics type !\n");
			retv = -1;
			break;
		}
	} while (--times);

	return retv;
}

int imgflow_get_AWB_statistics_data(int chan_id, u8 change_AWB_gain_enable)
{
	int retv = 0;
	img_normal_stats_t *normal_stats = NULL;
	int fd_iav;
	int i = 0;

	fd_iav = amba_img_flow_info.fd_iav;
	for (i = 0; i < amba_img_flow_info.chan_num; i++) {
		memcpy(&(cus_img_cfg[i]),&amba_img_flow_info.flow_chan_pkg[i].img_cfg,sizeof(img_config_info_t));
	}
	if(get_statis_zero_copy == 1){
		cus_prepare_to_get_stats_mmap(&cus_g_aaa_stats_data_ex_map, &cus_g_stats_ex_mmap);
	}else{
		cus_prepare_to_get_stats(&cus_g_aaa_stats_data_ex, &cus_g_stats_ex);
	}
	if(get_statis_zero_copy == 1){
		img_get_aaa_stats_mmap(fd_iav, &cus_g_aaa_stats_data_ex_map);
		parse_aaa_data_mmap(&cus_g_aaa_stats_data_ex_map, cus_img_cfg, &cus_mv_chan_aaa_stats_ex);
	}else{
		img_get_lastest_aaa_stats(fd_iav, &cus_g_aaa_stats_data_ex);
		parse_aaa_data(&cus_g_aaa_stats_data_ex, cus_img_cfg, &cus_mv_chan_aaa_stats_ex);
	}
	printf("\n=== Channel[%d] ===\n", chan_id);
	normal_stats = &cus_mv_chan_aaa_stats_ex.chan_aaa_stats[chan_id].img_aaa_stats.normal_stats;
	printf("current mono pts = %llu\n",normal_stats->tile_info.mono_pts);
	//printf("get_statis_zero_copy = %d\n", get_statis_zero_copy);

	retv = AWB_data_changeGain(normal_stats->awb_info,
		(normal_stats->tile_info.awb.awb_tile_num_col)+1,
		(normal_stats->tile_info.awb.awb_tile_num_row)+1, chan_id, change_AWB_gain_enable);

	return retv;
}

int imgflow_get_AE_statistics_data(int chan_id, u8 change_AE_target_enable)
{
	int retv = 0;
	img_normal_stats_t *normal_stats = NULL;
	int fd_iav;
	int i = 0;

	//	printf("Get times [1~65535]:");
	//	times = input_value(1, 65535);

	fd_iav = amba_img_flow_info.fd_iav;
	for (i = 0; i < amba_img_flow_info.chan_num; i++) {
		memcpy(&(cus_img_cfg[i]),&amba_img_flow_info.flow_chan_pkg[i].img_cfg,sizeof(img_config_info_t));
	}
	//get_config_info(fd_iav, &chan_num, cus_img_cfg, cus_vin_aaa_info);
	//G_mw_info.chan_num = chan_num;
	if(get_statis_zero_copy == 1){
		cus_prepare_to_get_stats_mmap(&cus_g_aaa_stats_data_ex_map, &cus_g_stats_ex_mmap);
	}else{
		cus_prepare_to_get_stats(&cus_g_aaa_stats_data_ex, &cus_g_stats_ex);
	}
	if(get_statis_zero_copy == 1){
		img_get_aaa_stats_mmap(fd_iav, &cus_g_aaa_stats_data_ex_map);
		parse_aaa_data_mmap(&cus_g_aaa_stats_data_ex_map, cus_img_cfg, &cus_mv_chan_aaa_stats_ex);
	}else{
		img_get_lastest_aaa_stats(fd_iav, &cus_g_aaa_stats_data_ex);
		parse_aaa_data(&cus_g_aaa_stats_data_ex, cus_img_cfg, &cus_mv_chan_aaa_stats_ex);
	}
	//printf("\n=== Channel[%d] ===\n", chan_id);
	normal_stats = &cus_mv_chan_aaa_stats_ex.chan_aaa_stats[chan_id].img_aaa_stats.normal_stats;
	//printf("current mono pts = %llu\n",normal_stats->tile_info.mono_pts);

	//directly take out the data from stats, do average then change the target
	retv = AE_data_changeTarget(normal_stats->ae_info,
		(normal_stats->tile_info.cfa_ae.ae_tile_num_col)+1,
		(normal_stats->tile_info.cfa_ae.ae_tile_num_row)+1, chan_id, change_AE_target_enable);	
	//printf("col = %d, row = %d, normal_stats = %X, %p\n", (normal_stats->tile_info.cfa_ae.ae_tile_num_col)+1, (normal_stats->tile_info.cfa_ae.ae_tile_num_row)+1, normal_stats, normal_stats);
	
	return retv;
}

int imgflow_get_aaa_state(int* p_state)
{
	int rval = 0;
	do{
		if(p_state == NULL){
			IFA_ERROR("the input of imgflow_get_aaa_state have NULL pointer\n");
			rval = -1;
			break;
		}
		*p_state = amba_img_flow_info.aaa_state;
	}while(0);

	return rval;
}
