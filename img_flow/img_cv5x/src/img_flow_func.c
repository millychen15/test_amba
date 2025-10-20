/*
 * img_flow_func.c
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

#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <pthread.h>
#include <semaphore.h>

#include "basetypes.h"
#include "iav_common.h"
#include "iav_ioctl.h"
#include "img_struct_arch.h"
#include "img_api_arch.h"

#include "iav_common.h"
#include "iav_ioctl.h"
#include "img_generic_arch.h"
#include "img_flow_func.h"


#define	AAA_LUA_PATH	"/usr/share/ambarella/idsp"

img_gen_info_t amba_img_flow_info;
int get_statis_zero_copy = 0;
/* for ae line config */
extern char g_lua_file[512];
static lua_iq_config_t g_lua_config;
#define	THREAD_NAME_IR_PROC		"flow.ir"
#define	THREAD_NAME_TML_PROC	"flow.tml"
#define	THREAD_NAME_SLOW_SHT_PROC	"flow.slow_sht"
#define	THREAD_NAME_AMAGE_PROC	"flow.amage"
#define	THREAD_IR_PROC_INIT_DELAY	6
static pthread_t ir_proc_thread_id = 0;
//static pthread_t tml_proc_thread_id = 0;
static pthread_t slow_sht_proc_thread_id = 0;
/* for production configuration */
product_info_t g_product_info = {
	.version = 0x030012,
	.mod_time = 0x20230606,
	.aaa_iq_config_lua_path = "",
	.product_cfg = {
		{
			.img_virtual_type = 0,
			.is_cus_tml_nuc = 0,
			.is_ik_force_update = 0,
			.is_least_res_proc = 0,
		},
	},
};
/* for amage server */
sem_t amage_srv_sem;
static pthread_t amage_id = 0;
static amage_config_t amage_cfg;

#define size_of_array(array) (sizeof(array)/sizeof(array[0]))

struct aaa_img_color_style{
    const char* name;
    img_color_style color_style;
};

static const struct aaa_img_color_style G_img_color_style[] = {
    {"tv",IMG_COLOR_TV},
    {"pc",IMG_COLOR_PC},
    {"still",IMG_COLOR_STILL},
    {"custom",IMG_COLOR_CUSTOM},
    {"number",IMG_COLOR_NUMBER},
};

struct aaa_awb_envi{
    const char* name;
    awb_environment_t awb_envi;
};

static const struct aaa_awb_envi G_awb_envi[] = {
    {"indoor",WB_ENV_INDOOR},
    {"incandescent",WB_ENV_INCANDESCENT},
    {"d4000",WB_ENV_D4000},
    {"d5000",WB_ENV_D5000},
    {"sunny",WB_ENV_SUNNY},
    {"cloudy",WB_ENV_CLOUDY},
    {"flash",WB_ENV_FLASH},
    {"fluorescent",WB_ENV_FLUORESCENT},
    {"fluorescent_h",WB_ENV_FLUORESCENT_H},
    {"underwater",WB_ENV_UNDERWATER},
    {"custom",WB_ENV_CUSTOM},
    {"outdoor",WB_ENV_OUTDOOR},
    {"automatic",WB_ENV_AUTOMATIC},
    {"number",WB_ENV_NUMBER},
};

struct aaa_awb_ctl_mode{
    const char* name;
    awb_control_mode_t awb_mode;
};

static const struct aaa_awb_ctl_mode G_awb_ctl_mode[] = {
    {"automatic",WB_AUTOMATIC},
    {"incandescent",WB_INCANDESCENT},
    {"d4000",WB_D4000},
    {"d5000",WB_D5000},
    {"sunny",WB_SUNNY},
    {"cloudy",WB_CLOUDY},
    {"flash",WB_FLASH},
    {"fluorescent",WB_FLUORESCENT},
    {"fluorescent_h",WB_FLUORESCENT_H},
    {"underwater",WB_UNDERWATER},
    {"custom",WB_CUSTOM},
    {"outdoor",WB_OUTDOOR},
    {"number",WB_MODE_NUMBER},
};

struct aaa_awb_work_method{
    const char* name;
    awb_work_method_t work_method;
};

static const struct aaa_awb_work_method G_awb_work_method[]={
    {"normal",AWB_NORMAL},
    {"manual",AWB_MANUAL},
    {"grey_world",AWB_GREY_WORLD},
    {"method_number",AWB_METHOD_NUMBER},
};

struct aaa_awb_fail_remedy{
    const char* name;
    awb_failure_remedy_t fail_remedy;
};

static const struct aaa_awb_fail_remedy G_awb_fail_remedy[]={
    {"fail_do_nothing",AWB_FAIL_DO_NOTHING},
    {"const_gain",AWB_FAIL_CONST_GAIN},
    {"fail_number",AWB_FAIL_NUMBER},
};

extern u8 exit_ir_proc_loop_flag;
extern u8 exit_slow_shu_proc_loop_flag;
extern u8 exit_tml_proc_loop_flag;

extern int get_img_gen_info(img_gen_info_t *p_img_flow_info);
extern int init_amba_aaa_lib(img_gen_info_t *p_img_flow_info);
extern int create_ir_led_ctrl_loop(img_gen_info_t *p_img_flow_info, ir_proc_config_t *p_irpoc_cfg);
extern int create_tml_ctrl_loop(int fd_iav,int chan_num,img_config_info_t* p_img_cfg,tml_proc_config_t* p_tpoc_cfg);
extern int create_slow_sht_ctrl_loop(img_gen_info_t* p_img_flow_info, img_gen_ae_line_param *p_ae_param);
extern int destroy_ir_led_ctrl_loop();
extern int destroy_tml_ctrl_loop();
extern int destroy_slow_sht_ctrl_loop();

void wait_irq_count(int num)
{
	u16 channel_map = (1 << amba_img_flow_info.chan_num) - 1;

	do {
		ioctl(amba_img_flow_info.fd_iav, IAV_IOC_WAIT_NEXT_IDSP_FRAME, channel_map);
	} while (--num > 0);
}

static int get_aaa_lua_config(lua_iq_config_t* p_lua_cfg,int chan_num, product_info_t p_product_info)
{
	int reval=0;
	char lua_file[512];
	if (access(p_product_info.aaa_iq_config_lua_path, 0) < 0){
		snprintf(lua_file, sizeof(lua_file), "%s/aaa_iq_config.lua",AAA_LUA_PATH);
		if (access(lua_file, 0) < 0) {
			IFA_ERROR("Can't find iq config lua file:%s\n",lua_file);
			reval =-1;
		}else{
			reval=parser_iq_config(lua_file,p_lua_cfg,chan_num);
			if(reval<0){
				IFA_ERROR("parser_iq_config failed\n");
			}
		}
	}else{
		reval=parser_iq_config(p_product_info.aaa_iq_config_lua_path,p_lua_cfg,chan_num);
		if(reval<0){
			IFA_ERROR("parser_iq_config failed\n");
		}
	}

	return reval;
}
static int config_product_info(img_gen_info_t *p_img_flow_info,product_info_t* p_product_info)
{
	img_config_info_t *p_img_cfg = NULL;
	if(p_product_info == NULL){
		return -1;
	}
	if(strlen(p_product_info->aaa_iq_config_lua_path) == 0){
		snprintf(g_lua_file, sizeof(g_lua_file), "%s/aaa_iq_config.lua", IMGPROC_PARAM_PATH);
	}else{
		memcpy(g_lua_file, p_product_info->aaa_iq_config_lua_path, sizeof(g_lua_file));
	}
	for(int chan_id = 0; chan_id < p_img_flow_info->chan_num; chan_id++){
		p_img_cfg = &(p_img_flow_info->flow_chan_pkg[chan_id].img_cfg);
		p_img_cfg->img_virtual_type = p_product_info->product_cfg[chan_id].img_virtual_type;
		p_img_cfg->is_cus_tml_nuc=p_product_info->product_cfg[chan_id].is_cus_tml_nuc;
		p_img_cfg->is_least_res_proc=p_product_info->product_cfg[chan_id].is_least_res_proc;
		p_img_cfg->is_ik_force_update=p_product_info->product_cfg[chan_id].is_ik_force_update;
	}
	return 0;
}

static u8 get_boot_mode(img_gen_info_t *p_img_flow_info)
{
	struct iav_system_info *system_info = NULL;
	struct iav_queryinfo query_info;

	memset(&query_info, 0, sizeof(query_info));
	query_info.qid = IAV_INFO_SYSTEM;
	system_info = &query_info.arg.system_info;
	system_info->query_source = SYSTEM_PROCESS_GENERIC;

	if (ioctl(p_img_flow_info->fd_iav, IAV_IOC_QUERY_INFO, &query_info) < 0) {
		IFA_ERROR("query system info failed. use normal boot by default\n");
		system_info->boot_mode = SYSTEM_NORMAL_BOOT;
	}

	return system_info->boot_mode;
}
static int print_imgalgo_aeb_adj_version()
{
	int rval = 0;
	img_lib_version_t p_img_algo_info;
	img_version_t p_adj_version;
	img_version_t p_aeb_version;

	img_algo_get_lib_version(&p_img_algo_info);
	IFA_INFO("img algo lib version : %d \n\tLast updated time: %x\n",
		((p_img_algo_info.major << 16) | (p_img_algo_info.minor << 8) |(p_img_algo_info.patch)), p_img_algo_info.mod_time);

	for(int chan_id=0;chan_id<amba_img_flow_info.chan_num;chan_id++){
		if(get_adj_version_info(&amba_img_flow_info,&p_adj_version, chan_id)<0){
			IFA_ERROR("get_adj_version_info[chan_id=%d]\n",chan_id);
			rval = -1;
		}else{
			IFA_INFO("[chan-%d]ADJ parameter version : %lld \n\tLast updated date: %x\n\tLast updated time: %x\n",
				chan_id, p_adj_version.version, p_adj_version.mod_date, p_adj_version.mod_time);
		}
		if(get_aeb_version_info(&amba_img_flow_info,&p_aeb_version, chan_id)<0){
			IFA_ERROR("get_aeb_version_info[chan_id=%d]\n",chan_id);
			rval = -1;
		}else{
			IFA_INFO("[chan-%d]AEB parameter version : %lld \n\tLast updated date: %x\n\tLast updated time: %x\n",
				chan_id, p_aeb_version.version, p_aeb_version.mod_date, p_aeb_version.mod_time);
		}
	}

	return rval;
}

int do_prepare_aaa(void)
{
	IFA_INFO("AAA prepare start.\n");
	u8 boot_mode = SYSTEM_NORMAL_BOOT;
	if (amba_img_flow_info.aaa_state != AAA_STATE_STOPPED) {
		IFA_INFO("aaa has %s!\n",
			(amba_img_flow_info.aaa_state == AAA_STATE_PREPARED) ?
			"prepared" : "started");
		return 0;
	}
	if(get_img_gen_info(&amba_img_flow_info)<0){
		IFA_ERROR("get_img_gen_info\n");
		return -1;
	}
	if(config_product_info(&amba_img_flow_info,&g_product_info)<0){
		IFA_DEBUG("config_product_info\n");
		return -1;
	}
	if(get_aaa_lua_config(&g_lua_config,amba_img_flow_info.chan_num,g_product_info)<0){
		IFA_ERROR("get_aaa_lua_config\n");
		return -1;
	}
	if(img_set_stats_zero_copy_enable(g_lua_config.statis_zero_copy_enable) < 0){
		IFA_ERROR("Failed. Can't get the enable flag of report or copy !\n");
		return -1;
	}
	get_statis_zero_copy = g_lua_config.statis_zero_copy_enable;
	boot_mode = get_boot_mode(&amba_img_flow_info);
	if(boot_mode == SYSTEM_FAST_BOOT){
		IFA_DEBUG("Into fast boot\n");
	}
	if(init_amba_aaa_lib(&amba_img_flow_info)<0){
		IFA_ERROR("init_amba_aaa_lib\n");
		return -1;
	}
	if(collect_def_param_binfile(&amba_img_flow_info)<0){
		IFA_ERROR("collect_def_param_binfile\n");
		return -1;
	}

	/* update prepare_aaa_data, such as filename, some items. */
	if (amba_img_flow_info.extra_func.do_update_prepare_aaa_data) {
		amba_img_flow_info.extra_func.do_update_prepare_aaa_data(NULL);
	}
	if (load_binary_file(&amba_img_flow_info,boot_mode) < 0) {
		IFA_ERROR("load_binary_file fail\n");
		return -1;
	}
	if(print_imgalgo_aeb_adj_version()<0){
		IFA_ERROR("print_imgalgo_aeb_adj_version\n");
		return -1;
	}
	/* Do the extra function. */
	if (amba_img_flow_info.extra_func.do_extra_prepare_aaa) {
		amba_img_flow_info.extra_func.do_extra_prepare_aaa();
	}
	if (img_gen_nn_ctrl_exe(&amba_img_flow_info, amba_img_flow_info.fd_iav, 1) < 0) {
		IFA_ERROR("img_gen_nn_ctrol_exe fail\n");
		return -1;
	}
	if (img_prepare_isp(amba_img_flow_info.fd_iav)< 0 ) {
		IFA_ERROR("img_prepare_isp fail\n");
		return -1;
	}
	amba_img_flow_info.aaa_state = AAA_STATE_PREPARED;
	IFA_INFO("AAA prepare done.\n");

	return 0;
}
#if 0
int do_thermal_proc_thread(img_gen_info_t* p_img_flow_info)
{
	if(p_img_flow_info ==NULL){
		return -1;
	}
	int i=0;
	img_config_info_t img_cfg[IMG_MAX_VIN_CHANNEL_NUM];
	tml_proc_config_t tml_proc_cfg[IMG_MAX_VIN_CHANNEL_NUM]={0};
	int fd_iav=p_img_flow_info->fd_iav;
	int chan_num=p_img_flow_info->chan_num;
	u8 is_tml_loop_needed=0;
	for (i = 0; i < chan_num; i++) {
		img_cfg[i] = p_img_flow_info->flow_chan_pkg[i].img_cfg;
		if(img_cfg[i].flow_ctrl_info.is_tml_proc_flag){
			if(!img_cfg[i].is_cus_tml_nuc){
				is_tml_loop_needed++;
			}
			tml_proc_cfg[i].calib_mode = TML_CALIB_MODE_AUTO;//hard code
			tml_proc_cfg[i].raw_num=10;
			tml_proc_cfg[i].invert =p_img_flow_info->flow_chan_pkg[i].vin_aaa_info.is_negative_response;
			tml_proc_cfg[i].alpha=256;
			tml_proc_cfg[i].frequecy=60*33;
		}
	}
	if(is_tml_loop_needed>0){
		create_tml_ctrl_loop(fd_iav,chan_num,img_cfg,tml_proc_cfg);
	}
	return 0;
}
#endif
int do_ir_proc_thread(img_gen_info_t* p_img_flow_info)
{
	wait_irq_count(THREAD_IR_PROC_INIT_DELAY);
	int rval = 0;
	int chan_id = 0;
	int chan_num = 0;
	ir_proc_config_t ir_proc_cfg[IMG_MAX_VIN_CHANNEL_NUM] = {0};
	do{
		if(p_img_flow_info == NULL){
			IFA_ERROR("the input of do_ir_proc_thread has NULL pointer\n");
			rval = -1;
			break;
		}
		chan_num = p_img_flow_info->chan_num;
		for(chan_id = 0; chan_id < chan_num; chan_id++){
			ir_proc_cfg[chan_id].ir_proc_day_night_switch_enable = g_lua_config.iq_cfg[chan_id].ir_proc_day_night_switch_enable;
			ir_proc_cfg[chan_id].ir_proc_shield_warning_enable = g_lua_config.iq_cfg[chan_id].ir_proc_shield_warning_enable;
			ir_proc_cfg[chan_id].ir_led_ctrl_enable = g_lua_config.iq_cfg[chan_id].ir_led_ctrl_enable;
			ir_proc_cfg[chan_id].ir_proc_als_mode = g_lua_config.iq_cfg[chan_id].ir_proc_als_mode;
			ir_proc_cfg[chan_id].rgbir_day_to_night_threshold = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_day_to_night_threshold;
			ir_proc_cfg[chan_id].rgbir_night_to_day_threshold = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_night_to_day_threshold;
			ir_proc_cfg[chan_id].rgbir_day_to_night_sensitivity = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_day_to_night_sensitivity;
			ir_proc_cfg[chan_id].rgbir_night_to_day_sensitivity = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_night_to_day_sensitivity;
			ir_proc_cfg[chan_id].ir_switch_master_channel_id = g_lua_config.iq_cfg[chan_id].ir_switch_master_id;
			ir_proc_cfg[chan_id].rgb_vis_ratio = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_vis_ratio;
			ir_proc_cfg[chan_id].rgb_ir_mul_ratio = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_ir_mul_ratio;
			ir_proc_cfg[chan_id].rgb_day_to_night_threshold_r = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_day_to_night_threshold_r;
			ir_proc_cfg[chan_id].rgb_day_to_night_threshold_b = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_day_to_night_threshold_b;
			ir_proc_cfg[chan_id].rgb_night_to_day_threshold_r = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_night_to_day_threshold_r;
			ir_proc_cfg[chan_id].rgb_night_to_day_threshold_b = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_night_to_day_threshold_b;
			ir_proc_cfg[chan_id].rgb_day_to_night_sensitivity = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_day_to_night_sensitivity;
			ir_proc_cfg[chan_id].rgb_night_to_day_sensitivity = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_night_to_day_sensitivity;
			ir_proc_cfg[chan_id].rgb_normalize_unit_r = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_normalize_unit_r;
			ir_proc_cfg[chan_id].rgb_normalize_unit_b = g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_normalize_unit_b;
			ir_proc_cfg[chan_id].light_intensity_base = g_lua_config.iq_cfg[chan_id].light_intensity_base;
			ir_proc_cfg[chan_id].light_intensity_strength = g_lua_config.iq_cfg[chan_id].light_intensity_strength;
		}
		if(create_ir_led_ctrl_loop(p_img_flow_info, ir_proc_cfg) <0 ){
			IFA_ERROR("create_ir_led_ctrl_loop\n");
			rval = -1;
			break;
		}
	}while(0);

	return rval;
}

int do_slow_shutter_proc_thread(img_gen_info_t* p_img_flow_info)
{
	u8 id;
	u16 default_belt[CONFIG_AMBARELLA_MAX_CHANNEL_NUM];
	struct vindev_fps fps_mv;

	img_gen_ae_line_param ae_line_param[CONFIG_AMBARELLA_MAX_CHANNEL_NUM];
	img_gen_ae_line_param current_ae_line_param;

	for(id = 0; CHECK_CHAN_ID(id, p_img_flow_info->chan_num); ++id){
		if(get_aeb_ae_line_param(&ae_line_param[id], id) < 0){
			IFA_ERROR("get_aeb_ae_line_param\n");
			return -1;
		}
	}
	create_slow_sht_ctrl_loop(p_img_flow_info, ae_line_param);

	//Exit slow shutter task, restore the sensor framerate to default
	for(id = 0; CHECK_CHAN_ID(id, p_img_flow_info->chan_num); ++id){
		if(get_current_ae_line_param(&current_ae_line_param, id) < 0){
			IFA_ERROR("get_current_ae_line_param\n");
			return -1;
		}
		default_belt[id] = ae_line_param[id].ae_lines.ae_line_info[0].line_belt;

		if(current_ae_line_param.slow_shutter_enable){
			if(ae_line_param[id].current_vin_fps > ae_line_param[id].default_vin_fps){
				fps_mv.vsrc_id = p_img_flow_info->flow_chan_pkg[id].img_cfg.vsrc_id;
				fps_mv.fps = ae_line_param[id].default_vin_fps;
				set_vin_framerate(p_img_flow_info->fd_iav, &fps_mv);
				img_set_ae_loosen_belt(default_belt, 1 << id);
			}
		}
	}

	return 0;
}

int do_start_aaa(void)
{
	if (amba_img_flow_info.aaa_state != AAA_STATE_PREPARED) {
		IFA_INFO(" aaa has %s!\n", (amba_img_flow_info.aaa_state == AAA_STATE_STOPPED) ?
			"stopped" : "started");
		return 0;
	}
	if (img_start_aaa(amba_img_flow_info.fd_iav) < 0) {
		IFA_ERROR("start_aaa error!\n");
		return -1;
	}

	if(g_lua_config.ir_proc_enable == 1){
		if (pthread_create(&ir_proc_thread_id, NULL,(void *)do_ir_proc_thread, &amba_img_flow_info) != 0) {
			IFA_ERROR("Failed. Can't create thread <%s> !\n",THREAD_NAME_IR_PROC);
		}
		pthread_setname_np(ir_proc_thread_id, THREAD_NAME_IR_PROC);
	}
#if 0
	if (pthread_create(&tml_proc_thread_id, NULL,(void *)do_thermal_proc_thread, &amba_img_flow_info) != 0) {
		IFA_ERROR("Failed. Can't create thread <%s> !\n",THREAD_NAME_IR_PROC);
	}
	pthread_setname_np(tml_proc_thread_id, THREAD_NAME_TML_PROC);
#endif
	if (pthread_create(&slow_sht_proc_thread_id, NULL,(void *)do_slow_shutter_proc_thread, &amba_img_flow_info) != 0) {
		IFA_ERROR("Failed. Can't create thread <%s> !\n",THREAD_NAME_SLOW_SHT_PROC);
	}
	pthread_setname_np(slow_sht_proc_thread_id, THREAD_NAME_SLOW_SHT_PROC);
	//for amage server
	if(g_lua_config.amage_server_enable){
		int i=0;
		img_config_info_t img_config[IMG_MAX_VIN_CHANNEL_NUM];
		img_vin_info_t img_vin_info[IMG_MAX_VIN_CHANNEL_NUM];
		int fd_iav=amba_img_flow_info.fd_iav;
		int chan_num=amba_img_flow_info.chan_num;
		for (i = 0; i < chan_num; i++) {
			img_config[i] = amba_img_flow_info.flow_chan_pkg[i].img_cfg;
			img_vin_info[i].aaa_info = amba_img_flow_info.flow_chan_pkg[i].vin_aaa_info;
		}

		if(amage_id == 0){
			uintptr img_user_start =0;
			u32 img_buff_size =0;
	      	img_get_mem_info(&img_user_start,&img_buff_size);
			amage_cfg.fd_iav =fd_iav;
			amage_cfg.img_config =img_config;
			amage_cfg.vin_chan_num=chan_num;
			amage_cfg.p_vin_aaa_info=img_vin_info;
			amage_cfg.img_user_start = img_user_start;
			sem_init(&amage_srv_sem, 0, 0);
			if((pthread_create(&amage_id,NULL,(void*)launch_amage_server,(void*)&amage_cfg)!=0)) {
				printf("create amage thread fail!\n");
			}
			pthread_setname_np(amage_id, THREAD_NAME_AMAGE_PROC);
		}
		sem_wait(&amage_srv_sem);
		IFA_INFO("Amage server start done.\n");
	}

	/* Do the extra function. */
	if (amba_img_flow_info.extra_func.do_extra_start_aaa) {
		amba_img_flow_info.extra_func.do_extra_start_aaa();
	}
	amba_img_flow_info.aaa_state = AAA_STATE_STARTED;
	signal_aaa_flow_sem();
	IFA_INFO("AAA start done.\n");

	return 0;
}


int do_stop_aaa(void)
{
	img_lib_deinit_config_t deinit_cfg;

	if (amba_img_flow_info.aaa_state != AAA_STATE_STARTED) {
		IFA_INFO(" aaa has %s!\n", (amba_img_flow_info.aaa_state == AAA_STATE_STOPPED) ?
			"stopped" : "prepared");
		return 0;
	}
	/* dump aaa config when preload enable */
	if(g_lua_config.preload_enable){
		if(dump_aaa_param(AAA_BINARY_PATH,amba_img_flow_info.chan_num)<0){
			IFA_ERROR("dump_aaa_param error!\n");
			return -1;
		}
	}
	/* Do the extra function. */
	if (amba_img_flow_info.extra_func.do_extra_stop_aaa) {
		amba_img_flow_info.extra_func.do_extra_stop_aaa();
	}
#if 0
	if(ir_proc_thread_id != 0) {
		destroy_ir_led_ctrl_loop();
		if( pthread_join(ir_proc_thread_id, NULL) != 0) {
			printf("pthread join fail\n");
		}
		ir_proc_thread_id = 0;
		exit_ir_proc_loop_flag=0;
	}
	if(tml_proc_thread_id != 0) {
		destroy_tml_ctrl_loop();
		if( pthread_join(tml_proc_thread_id, NULL)!=0) {
			printf("pthread join fail\n");
		}
		tml_proc_thread_id = 0;
		exit_tml_proc_loop_flag=0;
	}
#endif

	if(slow_sht_proc_thread_id != 0) {
		destroy_slow_sht_ctrl_loop();
		if( pthread_join(slow_sht_proc_thread_id, NULL)!=0) {
			printf("pthread join fail\n");
		}
		slow_sht_proc_thread_id = 0;
		exit_slow_shu_proc_loop_flag=0;
	}
	/* amage */
	if(g_lua_config.amage_server_enable){
		suspend_amage_server();
		if(amage_id!=0){
			if( pthread_join(amage_id, NULL)!=0) {
				printf("pthread join fail\n");
			}
			amage_id =0;
		}
	}

	if (img_stop_aaa() < 0) {
		IFA_ERROR("stop aaa error!\n");
		return -1;
	}
//	usleep(1000);//fixme
	if (img_lib_deinit(&deinit_cfg) < 0) {
		IFA_ERROR("img_lib_deinit error!\n");
		return -1;
	}
	img_gen_nn_ctrl_destroy();

	IFA_INFO("AAA stop done.\n");
	amba_img_flow_info.aaa_state = AAA_STATE_STOPPED;

	return 0;
}

int write_lua_header(FILE *out)
{
	fprintf(out, "global = {\n");
	fprintf(out, "\tversion = 0x%x, --the version of config file(hex format)\n", g_lua_config.lua_version);
	fprintf(out, "\tmod = 0x%x, --the modified date(hex format)\n", g_lua_config.lua_mod);
	fprintf(out, "\tamage_server_enable = %d, --1:enable Amage server; 0:disable Amage server\n", g_lua_config.amage_server_enable);
	fprintf(out, "\tpreload_enable = %d, --0:disable preload and save; 1:enable preload and sa\n", g_lua_config.preload_enable);
	fprintf(out, "\tir_proc_enable = %d, --0:disable the ir proc; 1:enable the ir proc\n", g_lua_config.ir_proc_enable);
	fprintf(out, "\tstatis_zero_copy_enable = %d, --0:iav copy img stats to user 1:iav report img stats offset\n", g_lua_config.statis_zero_copy_enable);
	fprintf(out, "}\n");
	fprintf(out, "\n");

	return 0;
}

int write_algo_config_to_lua(FILE *out, ae_config_t* p_ae_cfg, awb_config_t* p_awb_cfg, api_adj_stuff_t* p_adj_cfg, int chan_id)
{
	if(p_ae_cfg == NULL || p_awb_cfg == NULL || p_adj_cfg == NULL){
		IFA_ERROR("write_algo_config_to_file input error\n");
		return -1;
	}
	int i,j,table_num;

	fprintf(out, "channel_%d = {\n", chan_id);
	fprintf(out, "\tload_adj_data_mode = %d, --0:load default binary; 1:load customer adj binary below\n", g_lua_config.iq_cfg[chan_id].load_adj_data_mode);
	fprintf(out, "\tadj_param_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].adj_path);
	fprintf(out, "\n");

	fprintf(out, "\tload_aeb_data_mode = %d, --0:load default binary; 1:load customer aeb binary below\n", g_lua_config.iq_cfg[chan_id].load_aeb_data_mode);
	fprintf(out, "\taeb_param_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].aeb_path);
	fprintf(out, "\n");

	fprintf(out, "\tload_cc_3d_data_mode = %d, --0:load default binary; 1:load customer cc_3d binary below\n", g_lua_config.iq_cfg[chan_id].load_cc_3d_data_mode);
	fprintf(out, "\tcc_3d_01_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].cc_3d_path[0]);
	fprintf(out, "\tcc_3d_02_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].cc_3d_path[1]);
	fprintf(out, "\tcc_3d_03_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].cc_3d_path[2]);
	fprintf(out, "\tcc_3d_04_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].cc_3d_path[3]);
	fprintf(out, "\n");

	fprintf(out, "\tload_awb_calibration_load_mode = %d, --0: don't load; 1:load default binary; 2:load customer binary below\n", g_lua_config.iq_cfg[chan_id].load_awb_cali_load_mode);
	fprintf(out, "\tawb_calibration_low_ct_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].awb_cali_low_ct_path);
	fprintf(out, "\tawb_calibration_high_ct_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].awb_cali_high_ct_path);
	fprintf(out, "\n");

	fprintf(out, "\tload_sbp_calibration_load_mode = %d, --0: don't load; 1:load default binary; 2:load customer binary below\n", g_lua_config.iq_cfg[chan_id].load_bpc_cali_load_mode);
	fprintf(out, "\tsbp_calibration_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].bpc_cali_path);
	fprintf(out, "\tload_vignette_calibration_load_mode = %d, --0: don't load; 1:load default binary; 2:load customer binary below\n", g_lua_config.iq_cfg[chan_id].load_vignette_cali_load_mode);
	fprintf(out, "\tvignette_calibration_low_ct_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].vignette_cali_low_ct_path);
	fprintf(out, "\tvignette_calibration_high_ct_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].vignette_cali_high_ct_path);
	fprintf(out, "\tload_ca_calibration_load_mode = %d, --0: don't load; 1:load default binary; 2:load customer binary below\n", g_lua_config.iq_cfg[chan_id].load_ca_cali_load_mode);
	fprintf(out, "\tca_calibration_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].ca_cali_path);
	fprintf(out, "\tca_calibration_compensation_ratio = %d, --0~1024, unit is 1024\n", g_lua_config.iq_cfg[chan_id].ca_cali_compensation_ratio );
	fprintf(out, "\n");

	fprintf(out, "\tload_aisp_nn_load_mode = %d, --0:load default binary; 1:load customer aisp nn binary below\n", g_lua_config.iq_cfg[chan_id].load_aisp_nn_data_mode);
	fprintf(out, "\taisp_nn_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].aisp_nn_path);
	fprintf(out, "\tload_aisp_key_load_mode = %d, --0:load default binary; 1:load customer aisp nn binary below\n", g_lua_config.iq_cfg[chan_id].load_aisp_key_data_mode);
	fprintf(out, "\taisp_key_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].aisp_key_path);
	fprintf(out, "\tload_aisp_digest_load_mode = %d, --0:load default binary; 1:load customer aisp digest binary below\n", g_lua_config.iq_cfg[chan_id].load_aisp_digest_data_mode);
	fprintf(out, "\taisp_digest_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].aisp_digest_path);
	fprintf(out, "\tload_aisp_cert_load_mode = %d, --0:load default binary; 1:load customer aisp CERT binary below\n", g_lua_config.iq_cfg[chan_id].load_aisp_cert_data_mode);
	fprintf(out, "\taisp_cert_binary_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].aisp_cert_path);
	fprintf(out, "\tload_aisp_config_mode = %d, --0:load default binary; 1:load customer aisp nn binary below\n", g_lua_config.iq_cfg[chan_id].load_aisp_config_mode);
	fprintf(out, "\taisp_config_file_name = \"%s\",\n", g_lua_config.iq_cfg[chan_id].aisp_config_path);
	fprintf(out, "\n");

	fprintf(out, "\tir_proc_day_night_switch_enable = %d, --0:don't run the day and night switch; 1:run the day and night switch\n", g_lua_config.iq_cfg[chan_id].ir_proc_day_night_switch_enable);
	fprintf(out, "\tir_proc_shield_warning_enable = %d, --0:don't run the shield warning; 1:run the shield warning\n", g_lua_config.iq_cfg[chan_id].ir_proc_shield_warning_enable);
	fprintf(out, "\tir_led_ctrl_enable = %d, --0:don't control the ir led; 1:control the ir led\n", g_lua_config.iq_cfg[chan_id].ir_led_ctrl_enable);
	fprintf(out, "\tir_proc_als_mode = %d, --0:rgbir sensor; 1:rgb sensor\n", g_lua_config.iq_cfg[chan_id].ir_proc_als_mode);
	fprintf(out, "\tir_proc_rgbir_config = {\n");
	fprintf(out, "\t\trgbir_day_to_night_threshold = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_day_to_night_threshold);
	fprintf(out, "\t\trgbir_night_to_day_threshold = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_night_to_day_threshold);
	fprintf(out, "\t\trgbir_day_to_night_sensitivity = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_day_to_night_sensitivity);
	fprintf(out, "\t\trgbir_night_to_day_sensitivity = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_night_to_day_sensitivity);
	fprintf(out, "\t},\n");
	fprintf(out, "\tir_proc_rgb_config = {\n");
	fprintf(out, "\t\trgb_vis_ratio = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_vis_ratio);
	fprintf(out, "\t\trgb_ir_mul_ratio = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_ir_mul_ratio);
	fprintf(out, "\t\trgb_day_to_night_threshold_r = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_day_to_night_threshold_r);
	fprintf(out, "\t\trgb_day_to_night_threshold_b = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_day_to_night_threshold_b);
	fprintf(out, "\t\trgb_night_to_day_threshold_r = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_night_to_day_threshold_r);
	fprintf(out, "\t\trgb_night_to_day_threshold_b = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_night_to_day_threshold_b);
	fprintf(out, "\t\trgb_day_to_night_sensitivity = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_day_to_night_sensitivity);
	fprintf(out, "\t\trgb_night_to_day_sensitivity = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_night_to_day_sensitivity);
	fprintf(out, "\t\trgb_normalize_unit_r = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_normalize_unit_r);
	fprintf(out, "\t\trgb_normalize_unit_b = %d,\n",g_lua_config.iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_normalize_unit_b);
	fprintf(out, "\t},\n");
	fprintf(out, "\tlight_intensity_base = %d,\n",g_lua_config.iq_cfg[chan_id].light_intensity_base);
	fprintf(out, "\tlight_intensity_strength = %d,\n",g_lua_config.iq_cfg[chan_id].light_intensity_strength);
	fprintf(out, "\n");

	fprintf(out, "\tuse_amba_default_aaa_config = %d, --0:use 3A config in this lua; 1:bypass this lua and use default 3A config\n", g_lua_config.iq_cfg[chan_id].use_amba_default_aaa_cfg);
	fprintf(out, "\tdebug_log_level = %d, --ae=0x1, awb=0x2, af=0x4, parser=0x8, main=0x10, hdr=0x20, debug=0x40, group_aaa=0x80\n", g_lua_config.iq_cfg[chan_id].debug_log_level);
	fprintf(out, "\tslow_shutter_ctrl = %d, --0: disable slow shutter; 1: enable slow shutter\n", g_lua_config.iq_cfg[chan_id].slow_shutter_ctrl);
	fprintf(out, "\n");

	// start to write adj config
	fprintf(out, "\timage_adjustment_config = {\n");
	fprintf(out, "\t\tadj_enable = %d, --0: disable ADJ; 1:enable ADJ\n",p_adj_cfg->adj_enable);
	for(i=0;i<(int)size_of_array(G_img_color_style);i++){
		if(G_img_color_style[i].color_style == p_adj_cfg->rgb2yuv_style){
			fprintf(out, "\t\trgb2yuv_style = \"%s\", --options: \"tv\", \"pc\", \"custom\"\n",G_img_color_style[i].name);
			break;
		}
	}
	fprintf(out,  "\t\timg_property = {\n");
	fprintf(out, "\t\t\tbrightness = %d,  --unit=1, range:-255-+255\n",p_adj_cfg->img_property.brightness);
	fprintf(out, "\t\t\tsaturation = %d, --unit=64, range:0-255\n",p_adj_cfg->img_property.saturation);
	fprintf(out, "\t\t\thue = %d, --unit=1, range:-15-+15\n",p_adj_cfg->img_property.hue);
	fprintf(out, "\t\t\tcontrast_config = {\n");
	fprintf(out, "\t\t\t\tmode = %d, --0:curve based; 1:auto\n",p_adj_cfg->img_property.contrast_config.mode);
	fprintf(out, "\t\t\t\tstrength = %d, --unit=64, range:0-128, 128 means the greatest contrast\n",p_adj_cfg->img_property.contrast_config.strength);
	fprintf(out, "\t\t\t},\n");
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tsharpen_property = {\n");
	fprintf(out, "\t\t\tcfa_noise_level_ratio = %d, --unit=8, range:24-192, lower value mean sharper effect\n",p_adj_cfg->sharpen_property.cfa_noise_level_ratio);
	fprintf(out, "\t\t\tcfa_extent_regular_ratio = %d, --unit=64\n",p_adj_cfg->sharpen_property.cfa_extent_regular_ratio);
	fprintf(out, "\t\t\tboth_max_change_ratio = %d, --unit=2, range:0-48, higher value mean sharper effect\n",p_adj_cfg->sharpen_property.both_max_change_ratio);
	fprintf(out, "\t\t\tsharpen_CoringidxScale_ratio = %d, --unit=32, higher value mean sharper effect\n",p_adj_cfg->sharpen_property.sharpen_CoringidxScale_ratio);
	fprintf(out, "\t\t\tsharpen_fractionalBits = %d, --unit=1, range:1-3, lower value mean sharper effect\n",p_adj_cfg->sharpen_property.sharpen_fractionalBits);
	fprintf(out, "\t\t\tasf_alpha_max_ratio = %d,\n",p_adj_cfg->sharpen_property.asf_alpha_max_ratio);
	fprintf(out, "\t\t\tasf_level_str_adj_str_ratio = %d, --unit=64\n",p_adj_cfg->sharpen_property.asf_level_str_adj_str_ratio);
	fprintf(out, "\t\t\tasf_directional_decide_ratio = %d, --unit=64\n",p_adj_cfg->sharpen_property.asf_directional_decide_ratio);
	fprintf(out, "\t\t\tfinal_sharpen_fir_specify_ratio = %d, --unit=64\n",p_adj_cfg->sharpen_property.final_sharpen_fir_specify_ratio);
	fprintf(out, "\t\t\tfinal_sharpen_fir_str_dir_ratio = %d, --unit=64\n",p_adj_cfg->sharpen_property.final_sharpen_fir_str_dir_ratio);
	fprintf(out, "\t\t\tfinal_sharpen_fir_str_iso_ratio = %d, --unit=64\n",p_adj_cfg->sharpen_property.final_sharpen_fir_str_iso_ratio);
	fprintf(out, "\t\t\tfinal_sharpen_sacle_coring_ratio = %d, --unit=64\n",p_adj_cfg->sharpen_property.final_sharpen_sacle_coring_ratio);
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tmctf_property = {\n");
	fprintf(out, "\t\t\tmctf_alpha_ratio = %d, --unit=8, range:24-256, lower value mean more dramatic effect\n",p_adj_cfg->mctf_property.mctf_alpha_ratio);
	fprintf(out, "\t\t\tmctf_threshold_ratio = %d, --unit=16, range0-256, higher value mean more dramatic effect\n",p_adj_cfg->mctf_property.mctf_threshold_ratio);
	fprintf(out, "\t\t\tmctf_adv_iso_noise_level_ratio = %d, --unit=16, range0-256, higher value mean more dramatic effect\n",p_adj_cfg->mctf_property.mctf_adv_iso_noise_level_ratio);
	fprintf(out, "\t\t\tmctf_temporal_max_change_ratio = %d, --unit=16, range0-256, higher value mean more dramatic effect\n",p_adj_cfg->mctf_property.mctf_temporal_max_change_ratio);
	fprintf(out, "\t\t\tmotion_detect_noise_base_ratio = %d, --unit=16, range0-256, higher value mean more dramatic effect\n",p_adj_cfg->mctf_property.motion_detect_noise_base_ratio);
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tcontrast_enhancement_input_table_cntl = {\n");
	fprintf(out, "\t\t\tmode = %d, --1:auto; 0:manual\n",p_adj_cfg->input_table_cntl.mode);
	fprintf(out, "\t\t\tinput_strength = %d, --unit 128 range:1-255\n",p_adj_cfg->input_table_cntl.input_str);
	fprintf(out, "\t\t\tinput_table = {\n");
	fprintf(out, "\t\t\t\t");
	get_input_table_num(&table_num);
	for(i=0;i<table_num;i++){
		if(i > 0 && (i & 0x7) == 0){
			fprintf(out, "\n\t\t\t\t");
		}
		fprintf(out, "%d,",p_adj_cfg->input_table_cntl.input_table[i]);
	}
	fprintf(out, "\n\t\t\t},\n");
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tcontrast_enhancement_output_table_cntl = {\n");
	fprintf(out, "\t\t\tmode = %d, --1:auto; 0:manual\n",p_adj_cfg->output_table_cntl.mode);
	fprintf(out, "\t\t\toutput_strength = %d, --unit 128 range:1-255\n",p_adj_cfg->output_table_cntl.output_str);
	fprintf(out, "\t\t\toutput_table = {\n");
	fprintf(out, "\t\t\t\t");
	get_output_table_num(&table_num);
	for(i=0;i<table_num;i++){
		if(i > 0 && (i & 0x7) == 0){
			fprintf(out, "\n\t\t\t\t");
		}
		fprintf(out, "%d,",p_adj_cfg->output_table_cntl.output_table[i]);
	}
	fprintf(out, "\n\t\t\t},\n");
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tcontrast_enhancement_boost_table_cntl = {\n");
	fprintf(out, "\t\t\tmode = %d, --1:auto; 0:manual\n",p_adj_cfg->boost_table_cntl.mode);
	fprintf(out, "\t\t\tboost_strength = {\n");
	fprintf(out, "\t\t\t\t");
	for(i=0;i<CE_BOOST_STR_SIZE;i++){
		fprintf(out, "%d,",p_adj_cfg->boost_table_cntl.boost_str[i]);
	}
	fprintf(out, "\n\t\t\t},\n");
	fprintf(out, "\t\t\tboost_table = {\n");
	fprintf(out, "\t\t\t\t");
	get_boost_table_num(&table_num);
	for(i=0;i<table_num;i++){
		if(i > 0 && (i & 0x7) == 0){
			fprintf(out, "\n\t\t\t\t");
		}
		fprintf(out, "%d,",p_adj_cfg->boost_table_cntl.boost_table[i]);
	}
	fprintf(out, "\n\t\t\t},\n");
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tgain_based_ce_boost_config = {\n");
	fprintf(out, "\t\t\tmode = %d,\n",p_adj_cfg->gain_based_ce_boost_cntl.mode);
	fprintf(out, "\t\t\tboost_strength_table = {\n");
	for(i=0;i<ADJ_MAX_ENTRY_NUM;i++){
		fprintf(out, "\t\t\t\t");
		for(j=0;j<CE_BOOST_STR_SIZE;j++){
			fprintf(out, "%d,",p_adj_cfg->gain_based_ce_boost_cntl.boost_str_table[i].boost_str[j]);
		}
		fprintf(out, "\n");
	}
	fprintf(out, "\t\t\t},\n");
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tdefog_strength_cntl = {\n");
	fprintf(out, "\t\t\tmode = %d, --1:enable; 0:disable\n",p_adj_cfg->defog_str_cntl.mode);
	fprintf(out, "\t\t\tdefog_strength = {\n");
	fprintf(out, "\t\t\t\t");
	for(i=0;i<DEFOG_STR_SIZE;i++){
		fprintf(out, "%d,",p_adj_cfg->defog_str_cntl.defog_str[i]);
	}
	fprintf(out, "\n\t\t\t}, --range:0-128\n");
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tcontrast_enhancement_input_output_config = {\n");
	fprintf(out, "\t\t\t--ce_gamma = %d, --unit=4096, invalid for linear, for buildin is 4096 and for 2xHDR is 4916\n",p_adj_cfg->ce_io_cfg.gma);
	fprintf(out, "\t\t\t--ce_offset = %d, --unit=1, invalid for linear, for buildin is 50 and for 2xHDR is 100\n",p_adj_cfg->ce_io_cfg.offset);
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tblackwhite_mode = %d, --0:disable, 1:enable\n",p_adj_cfg->bw_mode);
	fprintf(out, "\t\tsharpen_strength_level = %d, --default=6, range:0-11\n",p_adj_cfg->shp_str_level);
	fprintf(out, "\t\tmctf_strength_level = %d, --default=6 , range:0-11\n",p_adj_cfg->mctf_str_level);
	fprintf(out, "\t\twhitebalance_ratio = {\n");
	fprintf(out, "\t\t\twhitebalance_r_ratio = %d,\n",p_adj_cfg->wb_ratio.wb_r_ratio);
	fprintf(out, "\t\t\twhitebalance_b_ratio = %d,\n",p_adj_cfg->wb_ratio.wb_b_ratio);
	fprintf(out, "\t\t},\n");
	fprintf(out, "\t\tgroup_aaa_config = {\n");
	fprintf(out, "\t\t\tawb_mode = %d, --0:merge all statistics to one channel; 1:run AWB in each channel, use weight to switch\n",p_adj_cfg->group_aaa_cfg.group_awb_mode);
	fprintf(out, "\t\t\tcompensation_mode = %d, --0:disable; 1:static compensation;\n",p_adj_cfg->group_aaa_cfg.comp_mode);
	fprintf(out, "\t\t\t\t\t\t\t\t\t--2:dynamic compensation. For a group in N channels([VIN0, VIN1, VIN2, VIN3]), optimize N-1 overlap areas([VIN0, VIN1], [VIN1, VIN2], [VIN2, VIN3]);\n");
	fprintf(out, "\t\t\t\t\t\t\t\t\t--3:dynamic compensation. Optimize all overlap areas for circular stitching\n");
	fprintf(out, "\t\t\tstatic_compensation_wb_r_gain = %d, --unit=1024, static compenstaion R gain\n",p_adj_cfg->group_aaa_cfg.static_comp_wb_gain.r_gain);
	fprintf(out, "\t\t\tstatic_compensation_wb_g_gain = %d, --unit=1024, static compenstaion G gain\n",p_adj_cfg->group_aaa_cfg.static_comp_wb_gain.g_gain);
	fprintf(out, "\t\t\tstatic_compensation_wb_b_gain = %d, --unit=1024, static compenstaion B gain\n",p_adj_cfg->group_aaa_cfg.static_comp_wb_gain.b_gain);
	fprintf(out, "\t\t},\n");
	fprintf(out, "\t},\n");

	// start to write awb config
	fprintf(out, "\tawb_config = {\n");
	fprintf(out, "\t\tawb_enable = %d,\n",p_awb_cfg->api_awb_stuff.awb_enable);
	for(i=0;i<(int)size_of_array(G_awb_envi);i++){
		if(G_awb_envi[i].awb_envi == p_awb_cfg->api_awb_stuff.awb_env){
			fprintf(out, "\t\tawb_environment = \"%s\", --options: \"indoor\", \"incandescent\", \"d4000\", \"d5000\", \"sunny\", \"cloudy\", \"flash\", \"fluorescent\", \"fluorescent_h\", \"underwater\", \"custom\", \"outdoor\", \"automatic\"\n",G_awb_envi[i].name);
			break;
		}
	}
	for(i=0;i<(int)size_of_array(G_awb_ctl_mode);i++){
		if((G_awb_ctl_mode[i].awb_mode) == p_awb_cfg->api_awb_stuff.awb_mode){
			fprintf(out, "\t\tawb_mode = \"%s\", --options: \"automatic\", \"incandescent\", \"d4000\", \"d5000\", \"sunny\", \"cloudy\", \"flash\", \"fluorescent\", \"fluorescent_h\", \"underwater\", \"custom\", \"outdoor\"\n",G_awb_ctl_mode[i].name);
		}
	}
	for(i=0;i<(int)size_of_array(G_awb_work_method);i++){
		if(G_awb_work_method[i].work_method == p_awb_cfg->api_awb_stuff.awb_method){
			fprintf(out, "\t\tawb_method = \"%s\", --options: \"normal\", \"manual\", \"grey_world\"\n",G_awb_work_method[i].name);
		}
	}
	for(i=0;i<(int)size_of_array(G_awb_fail_remedy);i++){
		if(G_awb_fail_remedy[i].fail_remedy == p_awb_cfg->api_awb_stuff.awb_failure_remedy){
			fprintf(out, "\t\tawb_failure_remedy = \"%s\", --options: \"fail_do_nothing\", \"const_gain\",\n",G_awb_fail_remedy[i].name);
		}
	}
	fprintf(out, "\t\t--awb_speed = %d, --unit=1, rang:1-255, higher value mean higher AWB speed, default for linear is 128 while 160 for buildin and 2xHDR\n",p_awb_cfg->api_awb_stuff.awb_speed);
	fprintf(out, "\t\tcustom_gain = {\n");
	fprintf(out, "\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.cus_gain.r_gain);
	fprintf(out, "\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.cus_gain.g_gain);
	fprintf(out, "\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.cus_gain.b_gain);
	fprintf(out, "\t\t},\n");
	fprintf(out, "\t\tawb_calibration_infomation = {\n");
	fprintf(out, "\t\t\tawb_calibration_thre_r = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_thre_r);
	fprintf(out, "\t\t\tawb_calibration_thre_b = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_thre_b);

	fprintf(out, "\t\t\tawb_calibration_shift_org_gain_0 = {\n");
	fprintf(out, "\t\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[0].r_gain);
	fprintf(out, "\t\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[0].g_gain);
	fprintf(out, "\t\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[0].b_gain);
	fprintf(out, "\t\t\t},\n");

	fprintf(out, "\t\t\tawb_calibration_shift_org_gain_1 = {\n");
	fprintf(out, "\t\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[1].r_gain);
	fprintf(out, "\t\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[1].g_gain);
	fprintf(out, "\t\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[1].b_gain);
	fprintf(out, "\t\t\t},\n");

	fprintf(out, "\t\t\tawb_calibration_shift_ref_gain_0 = {\n");
	fprintf(out, "\t\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[0].r_gain);
	fprintf(out, "\t\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[0].g_gain);
	fprintf(out, "\t\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[0].b_gain);
	fprintf(out, "\t\t\t},\n");

	fprintf(out, "\t\t\tawb_calibration_shift_ref_gain_1 = {\n");
	fprintf(out, "\t\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[1].r_gain);
	fprintf(out, "\t\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[1].g_gain);
	fprintf(out, "\t\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[1].b_gain);
	fprintf(out, "\t\t\t},\n");
	fprintf(out, "\t\t},\n");
	fprintf(out, "\t},\n");

	// start to write ae config
	fprintf(out, "\tae_config = {\n");
	fprintf(out, "\t\tae_enable = %d, --0: disable AE; 1:enable AE\n",p_ae_cfg->api_ae_stuff.ae_enable);
	fprintf(out, "\t\t--ae_speed_level = %d, --unit=1, range:0-8, 8 is the fastest, default for linear is 5 while 8 for buildin and 2xHDR\n",p_ae_cfg->api_ae_stuff.ae_speed_level);
	fprintf(out, "\t\t--ae_auto_knee = %d, --range:0-255, default for linear and buildin is 128 while 64 for 2xHDR\n",p_ae_cfg->api_ae_stuff.ae_auto_knee);
	fprintf(out, "\t\tae_target_ratio = %d, --unit=1024, range:256-4096, 256 is 25%%, 512 is 50%%, 2048 is 200%%\n",p_ae_cfg->api_ae_stuff.ae_target_ratio);
	fprintf(out, "\t\tae_expo_ratio_first = %d, --0: old default expo method; 1: expo_ratio first; 2: long_shutter first\n",p_ae_cfg->api_ae_stuff.ae_expo_ratio_first);

	fprintf(out, "\t\tae_meter_config = {\n");
	fprintf(out, "\t\t\tmode = %d, -- 0: spot, 1: center, 2: average, 3: customer, 4: group, load ae_metering_table\n",p_ae_cfg->api_ae_stuff.ae_meter_cfg.mode);

	fprintf(out, "\t\t\tmeter_roi = { -- it will be loaded only when ae_metering_mode = 3 if channel's resolution is 4k or less than 4k, this table'size should be 12*8\n");
	fprintf(out, "\t\t\t\t");
	for(i=0;i<12*8;i++){
		if(i>0 && (i % 12 == 0)){
			fprintf(out, "\n\t\t\t\t");
		}
		fprintf(out, "%d, ",p_ae_cfg->api_ae_stuff.ae_meter_cfg.meter_roi[i]);
	}
	fprintf(out, "\n\t\t\t},\n");

	fprintf(out, "\t\t\t--[[\n");
	fprintf(out, "\t\t\tmeter_roi = { -- it will be loaded only when ae_metering_mode = 3; if channel's resolution is more than 4k, this table'size should be 24*16\n");
	fprintf(out, "\t\t\t\t");
	for(i=0;i<MAX_AE_TILE_NUM;i++){
		if(i>0 && (i % MAX_AE_TILE_COL == 0)){
			fprintf(out, "\n\t\t\t\t");
		}
		fprintf(out, "%d, ",p_ae_cfg->api_ae_stuff.ae_meter_cfg.meter_roi[i]);
	}
	fprintf(out, "\n\t\t\t},\n");
	fprintf(out, "\t\t\t]]\n");
	fprintf(out, "\t\t},\n");
	fprintf(out, "\t},\n");
	fprintf(out, "}\n");

	return 0;
}

int init_product_info(product_info_t *product_info)
{
	int i, ret = 0;
	product_config_t *config = NULL;
	static int is_init = 0;
	//printf("***init_product_info: in\n");
	do {
		if (is_init == 1) {
			//printf("***init_product_info -- is_init:%d\n", is_init);
			break;
		}
		if (product_info == NULL) {
			//printf("***init_product_info -- product_info:%s\n", product_info->aaa_iq_config_lua_path);
			IFA_ERROR("Failed to init product info: invalid pointer!\n");
			ret = -1;
			break;
		}
		config = product_info->product_cfg;
		for (i = 1; i < IMG_MAX_VIN_CHANNEL_NUM; i++) {
			memcpy(&config[i], &config[0], sizeof(product_config_t));
		}
		is_init = 1;
		//printf("***init_product_info -- end do-while\n");
	} while(0);
	//printf("***init_product_info: out, ret:%d\n",ret);
	return ret;
}
