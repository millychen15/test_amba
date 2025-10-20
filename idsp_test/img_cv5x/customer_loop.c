/*******************************************************************************
 * customer_loop.c
 *
 * History:
 *    2018/06/23 - [Teng Huang] created file
 *
 * Copyright (c) 2019 Ambarella International LP
 *
 * This file and its contents ( "Software" ) are protected by intellectual
 * property rights including, without limitation, U.S. and/or foreign
 * copyrights. This Software is also the confidential and proprietary
 * information of Ambarella International LP and its licensors. You may not use, reproduce,
 * disclose, distribute, modify, or otherwise prepare derivative works of this
 * Software or any portion thereof except pursuant to a signed license agreement
 * or nondisclosure agreement with Ambarella International LP or its authorized affiliates.
 * In the absence of such an agreement, you agree to promptly notify and return
 * this Software to Ambarella International LP.
 *
 * This file includes sample code and is only for internal testing and evaluation.  If you
 * distribute this sample code (whether in source, object, or binary code form), it will be
 * without any warranty or indemnity protection from Ambarella International LP or its affiliates.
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
 *******************************************************************************/

#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>

#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <assert.h>
#include <getopt.h>
#include <sched.h>
#include <signal.h>
#include "basetypes.h"
#include <pthread.h>

#include "iav_ioctl.h"
#include "ambas_imgproc_arch.h"
#include "AmbaDSP_ImgUtility.h"
#include "ambas_imgproc_ioctl_arch.h"

#include "img_struct_arch.h"
#include "img_api_arch.h"
#include "img_customer_interface_arch.h"

#include "img_generic_arch.h"

#define	IMGPROC_PARAM_PATH	"/usr/share/ambarella/idsp"

#ifndef AWB_UNIT_GAIN
#define AWB_UNIT_GAIN	1024
#endif

#ifndef CHECK_LIMIT
#define CHECK_LIMIT(x,low,high) MAX((low), MIN((x), (high)))
#endif

unsigned int time_curr=0, time_prev=0;
static const char* short_options = ""; // "ai";
static struct option long_options[] = {
	//{"amage_enable",0,0,'a'},
	//{"interact service",0,0,'i'},
};

static img_gen_info_t amba_img_flow_info;
//static int amage_enable =0;
static pthread_t amage_id=0;
sem_t amage_srv_sem;
static amage_config_t amage_cfg;
static int fd_iav =-1;
static int cus_vin_channel_num = 1;//4;
static struct img_statistics cus_g_aaa_stats_data;
static struct img_statistics cus_g_aaa_stats_data_ex;
static img_stats_data_t cus_g_stats;
static img_stats_data_t cus_g_stats_ex;
static multi_vin_chan_aaa_stats_t cus_mv_chan_aaa_stats;
static multi_vin_chan_aaa_stats_t cus_mv_chan_aaa_stats_ex;
static chan_aaa_config_info_t cus_chan_aaa_config_info[IMG_MAX_VIN_CHANNEL_NUM];
static aaa_output_t cus_aaa_output [IMG_MAX_VIN_CHANNEL_NUM];
static pthread_t cus_main_id = 0;
static pthread_t cus_stats_id = 0;
static u8 cus_main_exit_flag = 0;
static u8 cus_stats_exit_flag= 0;
static int cus_aaa_enable[IMG_MAX_VIN_CHANNEL_NUM];
static img_config_info_t cus_img_cfg[IMG_MAX_VIN_CHANNEL_NUM];
static u8 is_iav_exceptional[IMG_MAX_VIN_CHANNEL_NUM] = {0};
static u8 is_ik_pre_check_failed[IMG_MAX_VIN_CHANNEL_NUM]= {0};
static struct iav_vin_idsp_config aaa_vin_idsp_cfg_backup[IMG_MAX_VIN_CHANNEL_NUM] = {0};
extern awb_config_t awb_config[IMG_MAX_VIN_CHANNEL_NUM];
extern void launch_amage_server(amage_config_t* p_amage_cfg );
extern int ae_flow_control_init(chan_aaa_config_info_t* p_chan_aaa_cfg);
extern int ae_flow_control(int fd_iav,multi_vin_chan_aaa_stats_t* p_aaa_data,aaa_output_t *p_aaa_output);

unsigned int hdr_mode = AMBA_VIDEO_LINEAR_MODE;

static int cus_prepare_to_get_stats(struct img_statistics* p_stat,img_stats_data_t* p_img_aaa_stats_data)
{
	memset(p_stat, 0, sizeof(struct img_statistics));
	memset(p_img_aaa_stats_data, 0, sizeof(img_stats_data_t));
	/* set to 1 to enable querying extra raw data */
	memset(p_img_aaa_stats_data->query_extra_raw, 0, sizeof(p_img_aaa_stats_data->query_extra_raw));


	p_stat->cfa_statis= (void*)p_img_aaa_stats_data->cfa_stat;
	p_stat->rgb_statis = (void*)p_img_aaa_stats_data->rgb_stat;
	p_stat->vin_statis = (void*)p_img_aaa_stats_data->vin_stat;
	p_stat->sensor_statis = (void*)p_img_aaa_stats_data->sensor_hist_stat;/*sensor embedded statistics */

	p_stat->cfa_data_valid = p_img_aaa_stats_data->cfa_stat_valid;
	p_stat->rgb_data_valid = p_img_aaa_stats_data->rgb_stat_valid;
	p_stat->vin_data_valid = p_img_aaa_stats_data->vin_stat_valid;
	p_stat->sensor_data_valid =p_img_aaa_stats_data->sensor_hist_valid;

	return 0;
}

static int cus_prepare_to_get_latest_stats(struct img_statistics* p_stat,img_stats_data_t* p_img_aaa_stats_data)
{
	memset(p_stat, 0, sizeof(struct img_statistics));
	memset(p_img_aaa_stats_data, 0, sizeof(img_stats_data_t));
	/* set to 1 to enable querying extra raw data */
	memset(p_img_aaa_stats_data->query_extra_raw, 0, sizeof(p_img_aaa_stats_data->query_extra_raw));

	p_stat->cfa_statis= (void*)p_img_aaa_stats_data->cfa_stat;
	p_stat->rgb_statis = (void*)p_img_aaa_stats_data->rgb_stat;
	p_stat->vin_statis = (void*)p_img_aaa_stats_data->vin_stat;
	p_stat->sensor_statis = (void*)p_img_aaa_stats_data->sensor_hist_stat;/*sensor embedded statistics */

	p_stat->cfa_data_valid = p_img_aaa_stats_data->cfa_stat_valid;
	p_stat->rgb_data_valid = p_img_aaa_stats_data->rgb_stat_valid;
	p_stat->vin_data_valid = p_img_aaa_stats_data->vin_stat_valid;
	p_stat->sensor_data_valid =p_img_aaa_stats_data->sensor_hist_valid;
	p_stat->statis_pts_to_skip =p_img_aaa_stats_data->pre_stats_pts;

	return 0;
}

void cus_stats_loop(void* arg)
{
//	hal_init_vin_tick();
	cus_prepare_to_get_latest_stats(&cus_g_aaa_stats_data_ex,&cus_g_stats_ex);
	while(!cus_stats_exit_flag){
	//	printf("get------%lld,%lld\n",cus_g_aaa_stats_data_ex.statis_pts_to_skip[0],cus_g_aaa_stats_data_ex.statis_pts_to_skip[1]);
		img_get_lastest_aaa_stats(fd_iav,&cus_g_aaa_stats_data_ex);
		parse_aaa_data(&cus_g_aaa_stats_data_ex, cus_img_cfg,&cus_mv_chan_aaa_stats_ex);
	}
//	hal_deinit_vin_tick();
}

void cus_ae_algo()
{
}
static int cus_feed_iav_dsp_config(int vin_index,aaa_output_t* p_aaa_output,img_config_info_t* p_img_cfg,struct iav_vin_idsp_config* p_vin_idsp_cfg,u8 cfg_post_ctrl_mode)
{
	if(cfg_post_ctrl_mode==1){
		if(cus_mv_chan_aaa_stats.stats_update_flag[vin_index] ==0){
			return 0;
		}
#if 0
        if(amage_enable==1){
			return 0;
		}
#endif
	}
	uintptr img_user_start =0;
	u32 img_buff_size =0;

	ik_execute_container_t execute_info;
	if(ik_execute(vin_index,&execute_info)!=0){
		printf("ik_execute_config fails\n");
		return -1;
	}
	img_get_mem_info(&img_user_start,&img_buff_size);
	p_vin_idsp_cfg->idsp_cfg.chan_id =vin_index;
	p_vin_idsp_cfg->idsp_cfg.cfg_map = IDSP_CFG_TYPE_ISO;
	p_vin_idsp_cfg->idsp_cfg.iso_cfg.ik_id=execute_info.ik_id;
	p_vin_idsp_cfg->idsp_cfg.iso_cfg.iso_addr_offset=(uintptr)execute_info.p_flow_ctrl-img_user_start;
	if(p_aaa_output->raw_offset_info.update_flag){
		memcpy(p_vin_idsp_cfg->idsp_cfg.hdr_cfg.raw_offset,p_aaa_output->raw_offset_info.offset,MAX_EXPOSURE_NUM*sizeof(u32));
		p_vin_idsp_cfg->idsp_cfg.hdr_cfg.expo_num=p_img_cfg->expo_num;
		p_aaa_output->raw_offset_info.update_flag =0;
		p_vin_idsp_cfg->idsp_cfg.cfg_map |= IDSP_CFG_TYPE_HDR;
	}

	p_vin_idsp_cfg->apply_map |=IAV_APPLY_IDSP_CFG;

	return 0;
}
extern int hal_feed_sensor_shutter_agc_gp_info(int fd_iav,
									hdr_sensor_gp_t *p_sensor_gp,
									int chan_id,
									struct vindev_wdr_gp_info* p_vindev_wdr_gp);
static int cus_feed_iav_vin_config(int fd_iav,int index,aaa_output_t* p_aaa_output,img_config_info_t* p_img_cfg,
	struct iav_vin_idsp_config* p_vin_idsp_cfg)
{
	u8 expo_num = HDR_1X;
	u8 expo_id = 0;
	u8 update_flag = 0;
	ae_output_t *p_ae_output = NULL;
	if(p_img_cfg->sensor_ctrl){
		hdr_sensor_gp_t sensor_gp;
		update_flag = 0;
		expo_num = p_img_cfg->expo_num;

		p_ae_output = &p_aaa_output->ae_output[0];
		for (expo_id = 0; expo_id < expo_num; ++ expo_id){
			if (p_ae_output[expo_id].shutter_update || p_ae_output[expo_id].agc_update \
				|| p_aaa_output->rhs_info.update_flag) {
				++ update_flag;
				p_ae_output[expo_id].agc_update=0;
				p_ae_output[expo_id].shutter_update=0;
				p_ae_output[expo_id].iris_update=0;
				p_aaa_output->rhs_info.update_flag = 0;
			}
		}
		if(update_flag){
			memset(&sensor_gp, 0, sizeof(sensor_gp));
			sensor_gp.expo_num = expo_num;

			for (expo_id = 0; expo_id < expo_num; ++ expo_id) {
				sensor_gp.shutter_gp.shutter_info[expo_id] = p_ae_output[expo_id].shutter_index;
				sensor_gp.agc_gp.gain_info[expo_id] = p_ae_output[expo_id].agc_index;
				sensor_gp.rhs_gp.value[expo_id] = p_aaa_output->rhs_info.rhs[expo_id];
				//printf("ae output: %d ,%d ,%d\n",expo_id, sensor_gp.shutter_gp.shutter_info[expo_id],sensor_gp.agc_gp.gain_info[expo_id]);
			}
			if(hal_feed_sensor_shutter_agc_gp_info(fd_iav, &sensor_gp, index,&p_vin_idsp_cfg->vin_cfg)<0){
				printf("hal_feed_sensor_shutter_agc_gp_info failed\n");
				return -1;
			}
			p_vin_idsp_cfg->apply_map |=IAV_APPLY_VIN_CFG;
		//	printf("shutter =%d,agc=%d\n",p_ae_output[0].shutter_index,p_ae_output[0].agc_index);
		}
	}
	return 0;
}

static int cus_do_img_execute(int fd_iav,u8 cfg_post_ctrl_mode)
{//cfg_post_ctrl_mode:0--bypass,1--check stats update,2--no check/always apply
	int vin_index =0;
	for(vin_index =0;vin_index<cus_vin_channel_num;vin_index++){
		if(is_ik_pre_check_failed[vin_index]){
			continue;
		}else{
			struct iav_vin_idsp_config aaa_vin_idsp_cfg={0};
			if (is_iav_exceptional[vin_index] == 0) {
				aaa_vin_idsp_cfg.apply_map=IAV_APPLY_NONE;
				if(cus_feed_iav_dsp_config(vin_index,&cus_aaa_output[vin_index],&cus_img_cfg[vin_index],&aaa_vin_idsp_cfg,cfg_post_ctrl_mode)<0){
					printf("feed_iav_dsp_config failed:vin_index =%d\n",vin_index);
					continue;
				}
				if(cus_feed_iav_vin_config(fd_iav,vin_index,&cus_aaa_output[vin_index],&cus_img_cfg[vin_index],&aaa_vin_idsp_cfg)<0){
					printf("feed_iav_vin_config failed:vin_index =%d\n",vin_index);
					continue;
				}
			} else {
				aaa_vin_idsp_cfg = aaa_vin_idsp_cfg_backup[vin_index];
			}

			if(ioctl(fd_iav, IAV_IOC_SET_VIN_IDSP_CFG, &aaa_vin_idsp_cfg)<0){
				perror("IAV_IOC_SET_VIN_IDSP_CFG");
				is_iav_exceptional[vin_index] = 1;
				aaa_vin_idsp_cfg_backup[vin_index] = aaa_vin_idsp_cfg;
				return -1;
			} else {
				is_iav_exceptional[vin_index] = 0;
			}
		}
	}

	return 0;
}

static int cus_config_delays_to_iav(int fd_iav,chan_aaa_config_info_t* p_chan_aaa_cfg_info)
{
	int i=0;
	int index=0;
	u32 aaa_flow_type;
	sensor_config_t *p_sensor_cfg = NULL;
	struct iav_vin_idsp_delay_info iav_delay_info;

	memset (&iav_delay_info, 0, sizeof(struct iav_vin_idsp_delay_info));
	for(index = 0; index < cus_vin_channel_num; index++){
		p_sensor_cfg = &p_chan_aaa_cfg_info[index].sensor_config;
		aaa_flow_type = cus_img_cfg[index].amba_aaa_flow_type;

		if (cus_img_cfg[index].sensor_ctrl){
			iav_delay_info.vin.sht_agc[index].vsrc_id = cus_img_cfg[index].vsrc_id;
			if (aaa_flow_type == AMBA_AAA_FLOW_FOR_LINEAR ||aaa_flow_type == AMBA_AAA_FLOW_FOR_AR_BUILDIN_WDR) {
				iav_delay_info.vin.sht_agc[index].shutter_delays[0] = p_sensor_cfg->shutter_delay;
				iav_delay_info.vin.sht_agc[index].again_delays[0] = p_sensor_cfg->agc_delay;

			} else {
				for (i = 0; i < MAX_EXPOSURE_NUM; ++i){
					iav_delay_info.vin.sht_agc[index].shutter_delays[i] = p_sensor_cfg->hdr_delay.sht_delay.delay[i];
					iav_delay_info.vin.sht_agc[index].again_delays[i] = p_sensor_cfg->hdr_delay.agc_delay.delay[i];
					iav_delay_info.vin.sht_agc[index].dgain_delays[i] = p_sensor_cfg->hdr_delay.agc_delay.delay[i];
				}
			}
			iav_delay_info.vin.sht_agc[index].max_exposure_num=MAX_EXPOSURE_NUM;
		}
		if (aaa_flow_type == AMBA_AAA_FLOW_FOR_LINEAR ||aaa_flow_type == AMBA_AAA_FLOW_FOR_AR_BUILDIN_WDR) {
			iav_delay_info.idsp.delay[index] = 0;
		} else {
			iav_delay_info.idsp.delay[index] = p_sensor_cfg->hdr_delay.offset_delay.delay[0];
		}
	}
	if (ioctl(fd_iav, IAV_IOC_SET_VIN_IDSP_DELAY_INFO, &iav_delay_info) < 0) {
		perror("IAV_IOC_SET_VIN_IDSP_DELAY_INFO error");
		return -1;
	}

	return 0;
}
extern int hal_set_sensor_wb_gain(int fd_iav, wb_gain_t* p_wb_gain, int chan_id);
static void cus_set_wbgain_cmd(int fd_iav,aaa_output_t* p_aaa_output,u32 aaa_flow_type,int index)
{
	if(p_aaa_output->ae_output[0].dgain_update ==0 && p_aaa_output->awb_output.video_gain_update ==0){
		return;
	}
	u8 wb_by_sensor=0;
	wb_gain_t sns_wb_gain = {AWB_UNIT_GAIN, AWB_UNIT_GAIN, AWB_UNIT_GAIN};
	wb_gain_t next_wb_gain = p_aaa_output->awb_output.video_wb_gain;
	u32 dgain =p_aaa_output->ae_output[0].dgain;
	ik_wb_gain_t wb_gain, before_ce_wb_gain;
	int aaa_vin_type = cus_img_cfg[index].img_vin_type;
	ik_frontend_wb_gain_t frontend_wb_gain[MAX_EXPOSURE_NUM];
	u32 expo_index = 0;

	for(expo_index=0;expo_index<(u32)MAX_EXPOSURE_NUM;expo_index++){
		frontend_wb_gain[expo_index].r_gain=4096;
		frontend_wb_gain[expo_index].g_gain=4096;
		frontend_wb_gain[expo_index].b_gain=4096;
		frontend_wb_gain[expo_index].ir_gain=4096;
		frontend_wb_gain[expo_index].shutter_ratio =1;
	}

	u32 gain = (next_wb_gain.r_gain > next_wb_gain.b_gain) ? next_wb_gain.b_gain : next_wb_gain.r_gain;
	if (gain < AWB_UNIT_GAIN) {
		float ratio = (float) ((1024.0 / (float)gain) * 1024.0);
		next_wb_gain.r_gain = (u32)((float)next_wb_gain.r_gain * ratio + AWB_UNIT_GAIN - 1) >> 10;
		next_wb_gain.g_gain = (u32)((float)next_wb_gain.g_gain * ratio + AWB_UNIT_GAIN - 1) >> 10;
		next_wb_gain.b_gain = (u32)((float)next_wb_gain.b_gain * ratio + AWB_UNIT_GAIN - 1) >> 10;
	}

	if(aaa_flow_type ==AMBA_AAA_FLOW_FOR_AR_BUILDIN_WDR||
		aaa_flow_type ==AMBA_AAA_FLOW_FOR_DUAL_GAIN_CMPR_VS_HDR){
			wb_by_sensor =1;
	}
	wb_gain.gain_r= wb_by_sensor?4096:next_wb_gain.r_gain<<2;
	wb_gain.gain_g=wb_by_sensor?4096:next_wb_gain.g_gain<<2;
	wb_gain.gain_b=wb_by_sensor?4096:next_wb_gain.b_gain<<2;

	if(wb_by_sensor){
		sns_wb_gain.r_gain = next_wb_gain.r_gain;
		sns_wb_gain.g_gain = next_wb_gain.g_gain;
		sns_wb_gain.b_gain = next_wb_gain.b_gain;
		hal_set_sensor_wb_gain(fd_iav, &sns_wb_gain, index);
	}
	if(cus_img_cfg[index].isp_pipeline == ISP_PIPELINE_NN){
		for(expo_index=0;expo_index<cus_img_cfg[index].expo_num;expo_index++){
			frontend_wb_gain[expo_index].r_gain=wb_gain.gain_r*dgain*HDR_EXPOSURE_RATIO_UNIT>>12;
			frontend_wb_gain[expo_index].g_gain=wb_gain.gain_g*dgain*HDR_EXPOSURE_RATIO_UNIT>>12;
			frontend_wb_gain[expo_index].b_gain=wb_gain.gain_b*dgain*HDR_EXPOSURE_RATIO_UNIT>>12;
			frontend_wb_gain[expo_index].shutter_ratio =p_aaa_output->awb_output.shutter_ratio[expo_index];
			before_ce_wb_gain.gain_r =p_aaa_output->extra_gain<<2;
			before_ce_wb_gain.gain_g =p_aaa_output->extra_gain<<2;
			before_ce_wb_gain.gain_b =p_aaa_output->extra_gain<<2;
		}
	}else{
		if(aaa_flow_type >AMBA_AAA_FLOW_FOR_2X){
			for(expo_index=0;expo_index<cus_img_cfg[index].expo_num;expo_index++){
				if (aaa_vin_type != SENSOR_INPUT_RGBIR){
					frontend_wb_gain[expo_index].r_gain=wb_gain.gain_r*dgain*HDR_EXPOSURE_RATIO_UNIT>>12;
					frontend_wb_gain[expo_index].g_gain=wb_gain.gain_g*dgain*HDR_EXPOSURE_RATIO_UNIT>>12;
					frontend_wb_gain[expo_index].b_gain=wb_gain.gain_b*dgain*HDR_EXPOSURE_RATIO_UNIT>>12;
					frontend_wb_gain[expo_index].shutter_ratio =p_aaa_output->awb_output.shutter_ratio[expo_index];
					before_ce_wb_gain.gain_r =p_aaa_output->extra_gain<<2;
					before_ce_wb_gain.gain_g =p_aaa_output->extra_gain<<2;
					before_ce_wb_gain.gain_b =p_aaa_output->extra_gain<<2;
					//printf("case RGB\n");
				}else{
					frontend_wb_gain[expo_index].r_gain=wb_gain.gain_g*dgain*HDR_EXPOSURE_RATIO_UNIT>>12;
					frontend_wb_gain[expo_index].g_gain=wb_gain.gain_g*dgain*HDR_EXPOSURE_RATIO_UNIT>>12;
					frontend_wb_gain[expo_index].b_gain=wb_gain.gain_g*dgain*HDR_EXPOSURE_RATIO_UNIT>>12;
					frontend_wb_gain[expo_index].shutter_ratio =p_aaa_output->awb_output.shutter_ratio[expo_index];
					before_ce_wb_gain.gain_r=wb_gain.gain_r*dgain>>12;
					before_ce_wb_gain.gain_g=wb_gain.gain_g*dgain>>12;
					before_ce_wb_gain.gain_b=wb_gain.gain_b*dgain>>12;
					//printf("case RGBIR\n");
				}
			}
		}else{// for linear
			before_ce_wb_gain.gain_r=wb_gain.gain_r*dgain>>12;
			before_ce_wb_gain.gain_g=wb_gain.gain_g*dgain>>12;
			before_ce_wb_gain.gain_b=wb_gain.gain_b*dgain>>12;
		}
	}
	// printf("i=%d, wb gain r=%d,b=%d,dgain =%d\n",index,wb_gain.gain_r,wb_gain.gain_b,dgain);
	for(expo_index=0;expo_index<cus_img_cfg[index].expo_num;expo_index++){
		if(expo_index ==0){
			ik_set_exp0_frontend_wb_gain(index,&frontend_wb_gain[expo_index]);
		}else if(expo_index ==1){
			ik_set_exp1_frontend_wb_gain(index,&frontend_wb_gain[expo_index]);
		}else{
			ik_set_exp2_frontend_wb_gain(index,&frontend_wb_gain[expo_index]);
		}
	}
	ik_set_before_ce_wb_gain(index,&before_ce_wb_gain);
	p_aaa_output->awb_output.video_gain_update=0;
	p_aaa_output->ae_output[0].dgain_update =0;

}

static void cus_process_wb_dgain(int fd_iav ,aaa_output_t* p_aaa_output)
{
	int index=0;
	for(index=0;index<cus_vin_channel_num;index++){
		u32 aaa_flow_type = cus_img_cfg[index].amba_aaa_flow_type;
		aaa_output_t* p_ot=&p_aaa_output[index];
		cus_set_wbgain_cmd(fd_iav, p_ot, aaa_flow_type, index);
		u32 dgain =p_aaa_output[index].ae_output[0].dgain;
		config_parser_dgain(dgain,index);
	}
}

 static unsigned int display_AWB_data(awb_data_t *pAwb_data, u16 tile_num_col, u16 tile_num_row)
{
	u32 i, j, sum_r, sum_g, sum_b, y, cnt;

	cnt = y=sum_r = sum_g = sum_b = 0;

    if(tile_num_col!=32 || tile_num_row!=32)
    {
        printf("AWB tile err (%u,%u)\n",tile_num_row, tile_num_col);
    }

	//printf("== AWB CFA = [%dx%d] = [R : G : B]\n", tile_num_col, tile_num_row);

	for (i = 0; i < tile_num_row; ++i) {
		for (j = 0; j< tile_num_col; ++j) {
			sum_r += pAwb_data[i * tile_num_col + j].r_sum;
			sum_g += pAwb_data[i * tile_num_col + j].g_sum;
			sum_b += pAwb_data[i * tile_num_col + j].b_sum;
			cnt++;
		}
	}
	//printf("== AWB  CFA Total value == [R : G : B] -> [%d : %d : %d].\n",
	//	sum_r, sum_g, sum_b);
	//sum_r = (sum_r << 10) / sum_g;
	//sum_b = (sum_b << 10) / sum_g;
	//printf("== AWB = Normalized to 1024 [%d : 1024 : %d].\n",
	//	sum_r, sum_b);

	if(cnt)
		y = (sum_g/cnt) >> 6;
	return y;
}

unsigned int HistogramY[4][2] = {0};

static unsigned int Get_Hist_data(img_aaa_stats_t *aaa_stats, unsigned int ch)
{
    int i = 0, j=0;
    unsigned int sum[2] = {0}, sum_cnt[2] = {0};  // long / short
    unsigned int Y = 0;

     for (i=0; i<VIN_HISTOGRAM_BIN_NUM; i++)
     {
         for(j=0; j<2; j++) // long/short shutter
         {
             sum[j] += aaa_stats->vin_hist_info[j].hist_bin_g[i]*i;
             sum_cnt[j] += aaa_stats->vin_hist_info[j].hist_bin_g[i];
         }
     }

     for(j=0; j<2; j++)
     {
         if(sum_cnt[j])
         {
             HistogramY[ch][j] = sum[j] / sum_cnt[j];
         }
     }


    return 0;
}
 static int cus_process_ae_output(int fd_iav, aaa_output_t* p_aaa_output)
{
	return 0;
}

extern int calc_raw_offset(img_config_info_t* p_img_cfg,sensor_config_t* p_sensor_cfg,aaa_output_t* p_aaa_op,u32* raw_offset);
extern int hal_sensor_get_rhs_and_rawoffset(int fd_iav,aaa_output_t*  p_aaa_output,u32* raw_offset,u32* dyna_rhs,int chan_id);
static void cus_query_rawoffset_and_rhs(int fd_iav,img_config_info_t * p_img_cfg,aaa_output_t* p_aaa_output,
	chan_aaa_config_info_t* p_chan_aaa_cfg,int chan_id)
{
	u32 raw_offset[MAX_EXPOSURE_NUM]={0};
	u32 dyna_rhs[MAX_EXPOSURE_NUM]={0};
	u8 is_dyna_rhs=p_img_cfg->is_dyna_rhs;

	if(p_aaa_output->ae_output[0].shutter_index == 0xFFFF){
		return;
	}
	if(is_dyna_rhs){
		if(hal_sensor_get_rhs_and_rawoffset(fd_iav, p_aaa_output,raw_offset,dyna_rhs,chan_id)<0){
			memset(&p_aaa_output->rhs_info,0,sizeof(rhs_info_t));
			printf("hal_sensor_get_rhs_and_rawoffset failed\n");
		}
	}else{
		calc_raw_offset(p_img_cfg,&p_chan_aaa_cfg->sensor_config,p_aaa_output,raw_offset);
		memset(&p_aaa_output->rhs_info,0,sizeof(rhs_info_t));
	}
//	printf("raw_offset %d,%d--dyna_rhs %d,%d\n", raw_offset[0],raw_offset[1],dyna_rhs[0],dyna_rhs[1]);
	if(p_aaa_output->raw_offset_info.offset[0] !=raw_offset[0]||
		p_aaa_output->raw_offset_info.offset[1] !=raw_offset[1]||
		p_aaa_output->raw_offset_info.offset[2] !=raw_offset[2]){
			p_aaa_output->raw_offset_info.update_flag =1;
			memcpy(p_aaa_output->raw_offset_info.offset,raw_offset,MAX_EXPOSURE_NUM*sizeof(u32));
	}

	if(p_aaa_output->rhs_info.rhs[0] !=dyna_rhs[0]||
		p_aaa_output->rhs_info.rhs[1] !=dyna_rhs[1]||
		p_aaa_output->rhs_info.rhs[2] !=dyna_rhs[2]){
			p_aaa_output->rhs_info.update_flag =1;
			memcpy(p_aaa_output->rhs_info.rhs,dyna_rhs,MAX_EXPOSURE_NUM*sizeof(u32));
	}
}
static void cus_process_rawoffset_and_rhs(int fd_iav,img_config_info_t * p_img_cfg,
	aaa_output_t* p_aaa_output,	chan_aaa_config_info_t* p_chan_aaa_cfg)
{
	int vin_index=0;
	for(vin_index=0;vin_index<cus_vin_channel_num;vin_index++){
		u32 amba_aaa_flow_type=p_img_cfg[vin_index].amba_aaa_flow_type;
		if(amba_aaa_flow_type>AMBA_AAA_FLOW_FOR_2X){
			cus_query_rawoffset_and_rhs(fd_iav, &p_img_cfg[vin_index], \
				&p_aaa_output[vin_index],&p_chan_aaa_cfg[vin_index],vin_index);
		}
	}
}
extern int get_curr_system_gain(u32 *curr_system_gain);
static int get_curr_adj_index(int* adj_index)
{
	u32 system_gain[IMG_MAX_VIN_CHANNEL_NUM] = {0};
	int i=0;

	get_curr_system_gain(system_gain);
	for(i=0;i<cus_vin_channel_num;i++){
		adj_index[i] =SHUTTER_STEP_FOR_ADJ_INTERPO+((system_gain[i]/ 6) >> 17);
	}

	return 0;
}
static void cus_deinit_aaa_main()
{
	int i=0;
	for(i=0;i<cus_vin_channel_num;i++){
		awb_config[i].awb_pre_init_point = cus_aaa_output[i].awb_output.video_wb_gain;
		awb_config[i].awb_pre_ratio =cus_aaa_output[i].awb_output.shutter_ratio[0];
	//	printf("save: agc=%d\n,shutter =%d\n",ae_stuff[i].pre_init_agc_index,ae_stuff[i].pre_init_shutter_row);
		printf("cus_deinit_aaa_main %d,%d\n",awb_config[i].awb_pre_init_point.r_gain,awb_config[i].awb_pre_init_point.b_gain);
	}
	awb_flow_deinit();
}

extern void ae_flow_force_bypass(u8* bypass_flag);
extern void awb_flow_force_bypass(u8* bypass_flag);
static void img_bypass_flow(u8* bypass_flag)
{
	ae_flow_force_bypass(bypass_flag); //need to bypass ae to keep the status sync
	awb_flow_force_bypass(bypass_flag);
}

static void img_control_pre_check(int fd_iav,u8* bypass_flag)
{
	int vin_index =0;
	for(vin_index=0;vin_index<cus_vin_channel_num;vin_index++){
		bypass_flag[vin_index] =1;
		is_ik_pre_check_failed[vin_index]=1;
	}
	struct img_misc_info img_misc={0};
	if(ioctl(fd_iav, IAV_IOC_IMG_GET_MISC_INFO, &img_misc)<0){
		printf("IAV_IOC_IMG_GET_MISC_INFO failed\n");
		return;
	}
	ik_pre_execute_check_in_t ik_pre_exe_check_in={0};
	ik_pre_execute_check_out_t ik_pre_exe_check_out={0};

	for(vin_index=0;vin_index<cus_vin_channel_num;vin_index++){
		ik_pre_exe_check_in.ik_id_in_use =img_misc.ik_id_in_use[vin_index];
		//printf("ik_pre_exe_check_in.ik_id_in_use=%d\n",ik_pre_exe_check_in.ik_id_in_use);
		is_ik_pre_check_failed[vin_index]=!!ik_pre_execute_check(vin_index,&ik_pre_exe_check_in,&ik_pre_exe_check_out);
		bypass_flag[vin_index] =(is_ik_pre_check_failed[vin_index])||is_iav_exceptional[vin_index];
		/*if (is_ik_pre_check_failed[vin_index]) {
			IMG_MSG("is_ik_pre_check_failed=%d\n",is_ik_pre_check_failed[vin_index]);
		}*/
	}

}

void cus_main_loop(void* arg)
{
	int fd_iav=(int)(intptr_t)arg ;
	int adj_index[IMG_MAX_VIN_CHANNEL_NUM];
	struct timeval tv;
    // unsigned int avg_Y[IMG_MAX_VIN_CHANNEL_NUM] = {0};
    ik_frontend_wb_gain_t frontend_wb_gain[IMG_MAX_VIN_CHANNEL_NUM] = {0};
    hdr_shutter_gp_t sht_gp[IMG_MAX_VIN_CHANNEL_NUM] = {0};
    hdr_gain_gp_t hdr_gain_gp[IMG_MAX_VIN_CHANNEL_NUM] = {0};
    ik_wb_gain_t p_before_ce_wb_gain[IMG_MAX_VIN_CHANNEL_NUM] = {0};
	u8 is_bypass[IMG_MAX_VIN_CHANNEL_NUM] ={0};
	cus_prepare_to_get_stats(&cus_g_aaa_stats_data,&cus_g_stats);
	ae_flow_control_init(cus_chan_aaa_config_info);
	awb_flow_control_init(cus_chan_aaa_config_info);
	//init agc&shutter
	int index=0;
	for (index = 0; index < cus_vin_channel_num; ++index) {
		cus_aaa_output[index].awb_output.video_wb_gain.r_gain = AWB_UNIT_GAIN;
		cus_aaa_output[index].awb_output.video_wb_gain.g_gain = AWB_UNIT_GAIN;
		cus_aaa_output[index].awb_output.video_wb_gain.b_gain = AWB_UNIT_GAIN;
		cus_aaa_output[index].awb_output.shutter_ratio[0] =1;
		cus_aaa_output[index].awb_output.shutter_ratio[1] =1;
		cus_aaa_output[index].awb_output.shutter_ratio[2] =1;
		cus_aaa_output[index].awb_output.video_gain_update = 1;
		cus_aaa_output[index].ae_output[0].dgain =4096;
	}
	cus_config_delays_to_iav(fd_iav,cus_chan_aaa_config_info);
#if 0
	if (amage_enable) {
	    memset(cus_aaa_enable, 0, 4 * sizeof(u32));
	    img_adj_enable(cus_aaa_enable, UPDATE_ALL_VIN_CHANS);
	    awb_flow_enable(cus_aaa_enable, UPDATE_ALL_VIN_CHANS);
	}
#endif
	while(!cus_main_exit_flag){
		if(img_get_aaa_stats(fd_iav,&cus_g_aaa_stats_data)<0){
			printf("amba_img_dsp_3a_get_aaa_stat fail\n");
			continue;
		}
        gettimeofday(&tv, NULL);
        time_curr = tv.tv_sec * 1000 + tv.tv_usec/1000;
		if(parse_aaa_data(&cus_g_aaa_stats_data, cus_img_cfg, &cus_mv_chan_aaa_stats)<0){
			printf("parse_aaa_data fail\n");
			continue;
		}
		img_control_pre_check(fd_iav, is_bypass);
		img_bypass_flow(is_bypass);
        if(1){//(amage_enable==0){ //disable aaa if use Amage tool
			ae_flow_control(fd_iav, &cus_mv_chan_aaa_stats, cus_aaa_output);
		    awb_flow_control(&cus_mv_chan_aaa_stats,cus_aaa_output);
		//    cus_ae_algo(cus_aaa_output);

    	    /* calculation Y by statistic */
    	    img_normal_stats_t *normal_stats = NULL;
            int vin_index=0;

    	    for(vin_index=0;vin_index<cus_vin_channel_num;vin_index++){
    		    //normal_stats = &cus_mv_chan_aaa_stats_ex.chan_aaa_stats[vin_index].img_aaa_stats.normal_stats;
    		    normal_stats = &cus_mv_chan_aaa_stats.chan_aaa_stats[vin_index].img_aaa_stats.normal_stats;
    		    // avg_Y[vin_index] = display_AWB_data(normal_stats->awb_info, normal_stats->tile_info.awb.awb_tile_num_col+1, normal_stats->tile_info.awb.awb_tile_num_row+1);
                if (hdr_mode != AMBA_VIDEO_LINEAR_MODE)
                {
                    //Get_Hist_data(&cus_mv_chan_aaa_stats_ex.chan_aaa_stats[vin_index].img_aaa_stats, vin_index); // save to HistogramY
                    Get_Hist_data(&cus_mv_chan_aaa_stats.chan_aaa_stats[vin_index].img_aaa_stats, vin_index); // save to HistogramY
                }
    	    }

            if (hdr_mode != AMBA_VIDEO_LINEAR_MODE) {
                for(vin_index=0;vin_index<cus_vin_channel_num;vin_index++)
                {
                    img_get_hdr_sensor_shutter_group(fd_iav, &sht_gp[vin_index], vin_index);
                    img_get_hdr_sensor_agc_group(fd_iav, &hdr_gain_gp[vin_index], vin_index);
                    ik_get_exp0_frontend_wb_gain(vin_index, &frontend_wb_gain[vin_index]);
                    ik_get_before_ce_wb_gain(vin_index, &p_before_ce_wb_gain[vin_index]);
                }
            }
		    /* HDR parameters calculation */
		    cus_process_ae_output(fd_iav, cus_aaa_output );
		    /* shall always call func cus_process_rawoffset_and_rhs() to process rawoffset */
		    cus_process_rawoffset_and_rhs(fd_iav,cus_img_cfg,cus_aaa_output,cus_chan_aaa_config_info);
		    //******* adj ********//
		    get_curr_adj_index(adj_index);
		    img_runtime_adj(adj_index, cus_aaa_output ,&cus_mv_chan_aaa_stats,cus_chan_aaa_config_info); //include all ISP filter but set_wb_gain
		    /* pls add your filter ik_set_xxx here,before do_execute,which will replace the ones in img_runtime_adj*/
#ifdef CUSTOM_NN_LOOP
			//******* NN ********//
			img_runtime_nn(cus_img_cfg, cus_aaa_output, &cus_mv_chan_aaa_stats);
#endif
			cus_process_wb_dgain(fd_iav,cus_aaa_output);
        }
		cus_do_img_execute(fd_iav,1);
		// if (hdr_mode == AMBA_VIDEO_LINEAR_MODE)
		// {
		// 	printf("%010u ms - shutter_index %u, agc_index %u, AWB Y: %u %u, %u, %u\n"
		// 	, time_curr-time_prev
		// 	, cus_aaa_output[0].ae_output[0].shutter_index, cus_aaa_output[0].ae_output[0].agc_index
		// 	, avg_Y[0], avg_Y[1], avg_Y[2], avg_Y[3]);
		// }
		// else
		// {
		// 	printf("%010u ms - shutter_index %u, %u, agc_index %u, %u, dgain : %u, shutter_ratio %u, HY L: %u %u, %u, %u, S: %u %u, %u, %u, AWB Y: %u %u, %u, %u\n"
		// 		, time_curr-time_prev
		// 		, cus_aaa_output[0].ae_output[0].shutter_index,cus_aaa_output[0].ae_output[1].shutter_index, cus_aaa_output[0].ae_output[0].agc_index, cus_aaa_output[0].ae_output[1].agc_index
		// 	, p_before_ce_wb_gain[0].gain_g
		// 	, frontend_wb_gain[0].shutter_ratio
		// 		, HistogramY[0][0], HistogramY[1][0], HistogramY[2][0], HistogramY[3][0], HistogramY[0][1], HistogramY[1][1], HistogramY[2][1], HistogramY[3][1]
		// 		, avg_Y[0], avg_Y[1], avg_Y[2], avg_Y[3]);
		// }


		time_prev = time_curr;
	}
	cus_deinit_aaa_main();
}


int do_start_aaa(void)
{
	printf("cus:do_start_aaa\n");
	if(cus_main_id == 0) {
		cus_main_exit_flag = 0;
		pthread_create(&cus_main_id, NULL, (void*)cus_main_loop, (void*)(intptr_t)fd_iav);
	}
    if(cus_stats_id == 0) {
		cus_stats_exit_flag = 0;
    	pthread_create(&cus_stats_id, NULL, (void*)cus_stats_loop, (void*)(intptr_t)fd_iav);
	}
    uintptr user_start;
    u32 buff_size;
	/* start Amage service if possible */
#if 0
	if (amage_enable) {//have to update 3A_ON/OFF COTRL api by cusomter self!!!
		//pls search  "ConfigAAAControl" in amage_srv.c
		if(amage_id ==0){
			memset(&amage_cfg,0,sizeof(amage_config_t));
			amage_cfg.fd_iav =fd_iav;
			amage_cfg.img_config =cus_img_cfg;
			amage_cfg.vin_chan_num=cus_vin_channel_num;
            img_get_mem_info(&user_start, &buff_size);
            amage_cfg.img_user_start =user_start;
		//	amage_cfg.p_vin_aaa_info=vin_aaa_info;//only for shutter&agc transform.
			sem_init(&amage_srv_sem, 0, 0);
			if((pthread_create(&amage_id,NULL,(void*)launch_amage_server,(void*)&amage_cfg)!=0)){
				printf("create amage thread fail!\n");
			}
			sem_wait(&amage_srv_sem);
		}
	}
#endif
	printf("do_start_aaa done\n");

	amba_img_flow_info.aaa_state = AAA_STATE_STARTED;

    signal_aaa_flow_sem();
	return 0;
}

static void img_status_reset()
{
	int i=0;
	for(i=0;i<IMG_MAX_VIN_CHANNEL_NUM;i++){
		is_iav_exceptional[i] =0;
		is_ik_pre_check_failed[i] =0;
	}
}

static int cus_prepare_isp()
{
	int i=0;
	img_status_reset();
	img_adj_reset_filters(UPDATE_ALL_VIN_CHANS);
	if(img_adj_init_misc(fd_iav,cus_img_cfg,cus_chan_aaa_config_info)<0){
		return -1;
	}
	if(img_adj_retrieve_filters(cus_aaa_output,cus_chan_aaa_config_info)<0){
		return -1;
	}
	for(i=0;i<cus_vin_channel_num;i++){
		ik_set_aaa_stat_info(i, &cus_chan_aaa_config_info[i].img_tile_config);
	}
#ifdef CUSTOM_NN_LOOP
	if (img_nn_init_misc(cus_img_cfg) < 0) {
		return -1;
	}
#endif
	/* shall always call func cus_process_rawoffset_and_rhs() to process rawoffset */
	cus_process_rawoffset_and_rhs(fd_iav,cus_img_cfg,cus_aaa_output,cus_chan_aaa_config_info);

	if(cus_do_img_execute(fd_iav,check_iav_work(fd_iav))<0){
		return -1;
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
static int cus_load_binary_file(img_gen_info_t *p_img_flow_info,u8 boot_mode)
{
	int ret = 0;
	do {
		if ((ret = load_def_adj_bin(p_img_flow_info)) < 0) {
			IFA_ERROR("load_def_adj_bin error!\n");
			break;
		}
		if ((ret = load_def_aeb_bin(p_img_flow_info,cus_chan_aaa_config_info,1)) < 0) {
			IFA_ERROR("load_def_aeb_bin error!\n");
			break;
		}
		if ((ret = load_cc_bin(p_img_flow_info)) < 0) {
			IFA_ERROR("load_cc_bin error!\n");
			break;
		}
#ifdef CUSTOM_NN_LOOP
		if ((ret = load_nn_data(p_img_flow_info)) < 0) {
			IFA_ERROR("load_nn_data error!\n");
			break;
		}
#endif
	} while (0);

	return ret;
}
static void get_cus_img_config(img_config_info_t *img_cfg)
{
	int i;
	for (i = 0; i < amba_img_flow_info.chan_num; i++) {
		img_cfg[i] = amba_img_flow_info.flow_chan_pkg[i].img_cfg;
	}
}

static int Get_WDR_Mode(unsigned int uiCH, unsigned int *mode)
{
    struct vindev_mode t_vin_mode = {0};

    t_vin_mode.vsrc_id = uiCH;
    if (ioctl(fd_iav, IAV_IOC_VIN_GET_MODE, &t_vin_mode) < 0)
    {
        perror("IAV_IOC_VIN_GET_MODE");
        return -1;
    }
    *mode = t_vin_mode.hdr_mode;

    return 0;
}

static int load_aaa_default_param(void)
{

    char tmp_adj_file[128] = "";
    char tmp_aeb_file[128] = "";
    char tmp_cc_01_file[128] = "";
    char tmp_cc_02_file[128] = "";
    char tmp_cc_03_file[128] = "";
    char tmp_cc_04_file[128] = "";
    char tmp_cc_reg_file[128] = "";
	char tmp_nn_bin_file[128] = "";
	char tmp_key_bin_file[128] = "";
	char tmp_digest_bin_file[128] = "";
	char tmp_cert_bin_file[128] = "";
	char tmp_nn_lua_file[128] = "";
	img_config_info_t* p_img_cfg = &amba_img_flow_info.flow_chan_pkg[0].img_cfg;

	u8 boot_mode = get_boot_mode(&amba_img_flow_info);

	if(boot_mode==1)
    {
		IFA_DEBUG("Into fast boot\n");
	}

	if (Get_WDR_Mode(0, &hdr_mode) != 0)
    {
        printf("Amba_Get_HDR_Mode failed!!\n");
    }

#if 1 // imx678
	char sensor_name[] = "imx678";
	printf("Sensor ID 0x%x (imx678)\n", SENSOR_IMX678);
    if (hdr_mode == AMBA_VIDEO_LINEAR_MODE)   //linear mode
    {
		// if (p_img_cfg->isp_nn_enable == 1) {
		// 	sprintf(tmp_adj_file, "/usr/share/ambarella/idsp/ipc/adj_params/%s_rgb_linear_aliso_litenn_adj_param_ipc.bin", sensor_name);
		if (p_img_cfg->isp_pipeline != ISP_PIPELINE_NN) {
			sprintf(tmp_adj_file, "/usr/share/ambarella/idsp/ipc/adj_params/%s.rgb.linear.aliso.adj_param.ipc.bin", sensor_name);
		} else {
			sprintf(tmp_adj_file, "/usr/share/ambarella/idsp/ipc/adj_params/%s.rgb.linear.aisp.adj_param.ipc.bin", sensor_name);
		}
		printf("Sensor in Liner mode, %s\n", tmp_adj_file);
	} else
	{
		// if (p_img_cfg->isp_nn_enable == 1) {
		// 	sprintf(tmp_adj_file, "/usr/share/ambarella/idsp/ipc/adj_params/%s_rgb_2xhdr_aliso_litenn_adj_param_ipc.bin", sensor_name);
		if (p_img_cfg->isp_pipeline != ISP_PIPELINE_NN) {
			sprintf(tmp_adj_file, "/usr/share/ambarella/idsp/ipc/adj_params/%s.rgb.2xhdr.aliso.adj_param.ipc.bin", sensor_name);
		} else {
			sprintf(tmp_adj_file, "/usr/share/ambarella/idsp/ipc/adj_params/%s.rgb.2xhdr.aisp.adj_param.ipc.bin", sensor_name);
		}
		printf("Sensor in HDR mode, %s\n", tmp_adj_file);
	}
	sprintf(tmp_aeb_file, "/usr/share/ambarella/idsp/ipc/adj_params/%s.rgb.aeb_param.ipc.bin", sensor_name);
	sprintf(tmp_cc_01_file, "/usr/share/ambarella/idsp/ipc/cc_bins/%s.rgb.01_3D.ipc.bin", sensor_name);
	sprintf(tmp_cc_02_file, "/usr/share/ambarella/idsp/ipc/cc_bins/%s.rgb.02_3D.ipc.bin", sensor_name);
	sprintf(tmp_cc_03_file, "/usr/share/ambarella/idsp/ipc/cc_bins/%s.rgb.03_3D.ipc.bin", sensor_name);
	sprintf(tmp_cc_04_file, "/usr/share/ambarella/idsp/ipc/cc_bins/%s.rgb.04_3D.ipc.bin", sensor_name);
#ifdef CUSTOM_NN_LOOP
	if (p_img_cfg->isp_pipeline == ISP_PIPELINE_NN) {
		sprintf(tmp_nn_bin_file, "/usr/share/ambarella/idsp/aisp/aisp_rgb_%dx%d_nn.bin", p_img_cfg->raw_width, p_img_cfg->raw_height);
	} else {
		sprintf(tmp_nn_bin_file, "/sdcard/mmcblk2p1/aisp/md_nn_0.2.2_with_port_map.bin");
	}
	if (p_img_cfg->isp_pipeline == ISP_PIPELINE_NN) {
		sprintf(tmp_key_bin_file, "/usr/share/ambarella/idsp/aisp/dev_encrypt_pek.bin");
	} else {
		sprintf(tmp_key_bin_file, "/usr/share/ambarella/idsp/lite_nn/dev_encrypt_pek.bin");
	}
	if (p_img_cfg->isp_pipeline == ISP_PIPELINE_NN) {
		sprintf(tmp_digest_bin_file, "/usr/share/ambarella/idsp/aisp/dev_encrypt_pek.digest");
	} else {
		sprintf(tmp_digest_bin_file, "/usr/share/ambarella/idsp/lite_nn/dev_encrypt_pek.digest");
	}
	if (p_img_cfg->isp_pipeline == ISP_PIPELINE_NN) {
		sprintf(tmp_cert_bin_file, "/usr/share/ambarella/idsp/aisp/license_cert.bin");
	} else {
		sprintf(tmp_cert_bin_file, "/usr/share/ambarella/idsp/lite_nn/license_cert.bin");
	}
	if (hdr_mode == AMBA_VIDEO_LINEAR_MODE) {
		sprintf(tmp_nn_lua_file, "/usr/share/ambarella/idsp/aisp/aisp_%dx%d_linear_config.lua", p_img_cfg->raw_width, p_img_cfg->raw_height);
	} else {
		sprintf(tmp_nn_lua_file, "/usr/share/ambarella/idsp/aisp/aisp_%dx%d_2xhdr_config.lua", p_img_cfg->raw_width, p_img_cfg->raw_height);
	}
#endif
    printf("%s\n", tmp_aeb_file);
    printf("%s\n", tmp_cc_01_file);
    printf("%s\n", tmp_cc_02_file);
    printf("%s\n", tmp_cc_03_file);
    printf("%s\n", tmp_cc_04_file);
#ifdef CUSTOM_NN_LOOP
	printf("%s\n", tmp_nn_bin_file);
	printf("%s\n", tmp_key_bin_file);
	printf("%s\n", tmp_digest_bin_file);
	printf("%s\n", tmp_cert_bin_file);
	printf("%s\n", tmp_nn_lua_file);
#endif
#else // imx675
	printf("Sensor ID %d (IMX675)\n", SENSOR_IMX675);
    if (hdr_mode == AMBA_VIDEO_LINEAR_MODE)   //linear mode
    {
        sprintf(tmp_adj_file, "/usr/share/ambarella/idsp/ipc/adj_params/imx675_rgb_linear_aliso_adj_param_ipc.bin");
        printf("Sensor in Liner mode\n");
    } else
    {
        sprintf(tmp_adj_file, "/usr/share/ambarella/idsp/ipc/adj_params/imx675_rgb_2xhdr_aliso_adj_param_ipc.bin");
        printf("Sensor in HDR mode\n");
    }
    sprintf(tmp_aeb_file, "/usr/share/ambarella/idsp/ipc/adj_params/imx675_rgb_aeb_param_ipc.bin");
    sprintf(tmp_cc_01_file, "/usr/share/ambarella/idsp/ipc/cc_bins/imx675_rgb_01_3D_ipc.bin");
    sprintf(tmp_cc_02_file, "/usr/share/ambarella/idsp/ipc/cc_bins/imx675_rgb_02_3D_ipc.bin");
    sprintf(tmp_cc_03_file, "/usr/share/ambarella/idsp/ipc/cc_bins/imx675_rgb_03_3D_ipc.bin");
    sprintf(tmp_cc_04_file, "/usr/share/ambarella/idsp/ipc/cc_bins/imx675_rgb_04_3D_ipc.bin");
#endif
    sprintf(tmp_cc_reg_file, "/usr/share/ambarella/idsp/reg.bin");

    for (int i=0; i<cus_vin_channel_num; i++)
    {
    	memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_ADJ].filename,tmp_adj_file,sizeof(tmp_adj_file));
    	memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_AEB].filename,tmp_aeb_file,sizeof(tmp_aeb_file));
    	memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_CC_3D_0].filename,tmp_cc_01_file,sizeof(tmp_cc_01_file));
    	memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_CC_3D_1].filename,tmp_cc_02_file,sizeof(tmp_cc_02_file));
    	memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_CC_3D_2].filename,tmp_cc_03_file,sizeof(tmp_cc_03_file));
    	memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_CC_3D_3].filename,tmp_cc_04_file,sizeof(tmp_cc_04_file));
    	memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_CC_REG].filename,tmp_cc_reg_file,sizeof(tmp_cc_reg_file));
#ifdef CUSTOM_NN_LOOP
		if (amba_img_flow_info.flow_chan_pkg[i].img_cfg.isp_pipeline == ISP_PIPELINE_NN) {
			memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_AISP_NN].filename,tmp_nn_bin_file,sizeof(tmp_nn_bin_file));
			memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_AISP_KEY].filename,tmp_key_bin_file,sizeof(tmp_key_bin_file));
			memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_AISP_DIGEST].filename,tmp_digest_bin_file,sizeof(tmp_digest_bin_file));
			memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_AISP_CERT].filename,tmp_cert_bin_file,sizeof(tmp_cert_bin_file));
			memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_AISP_CONFIG].filename,tmp_nn_lua_file,sizeof(tmp_nn_lua_file));
		} else if (amba_img_flow_info.flow_chan_pkg[i].img_cfg.isp_nn_enable == 1) {
			amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_NN_MD].is_file_valid = 1;
			memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_NN_MD].filename,tmp_nn_bin_file,sizeof(tmp_nn_bin_file));
			memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_AISP_KEY].filename,tmp_key_bin_file,sizeof(tmp_key_bin_file));
			memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_AISP_DIGEST].filename,tmp_digest_bin_file,sizeof(tmp_digest_bin_file));
			memcpy(amba_img_flow_info.flow_chan_pkg[i].file_data[FILE_AISP_CERT].filename,tmp_cert_bin_file,sizeof(tmp_cert_bin_file));
		}
#endif
    }

    return 0;
}

int do_prepare_aaa(void)
{
    int chan_index;

	printf("cus:do_prepare_aaa\n");
//	u8 boot_mode=0;
	if (amba_img_flow_info.aaa_state != AAA_STATE_STOPPED) {
		printf("aaa has %s!\n",
			(amba_img_flow_info.aaa_state == AAA_STATE_PREPARED) ?
			"prepared" : "started");
		return 0;
	}
	if(get_img_gen_info(&amba_img_flow_info)<0){
		printf("get_img_flow_info\n");
		return -1;
	}

	cus_vin_channel_num = amba_img_flow_info.chan_num;


	if(init_amba_aaa_lib(&amba_img_flow_info)<0){
		printf("init_amba_aaa_lib\n");
		return -1;
	}

	get_cus_img_config(cus_img_cfg);

#if 1
	u8 boot_mode = get_boot_mode(&amba_img_flow_info);
	if(boot_mode==1){
		IFA_DEBUG("Into fast boot\n");
	}

	load_aaa_default_param();

	if (cus_load_binary_file(&amba_img_flow_info,boot_mode) < 0) {
		IFA_ERROR("load_binary_file fail\n");
		return -1;
	}
#endif
	for(chan_index = 0; chan_index < cus_vin_channel_num; chan_index++){
		for (int i = 0; i<MAX_EXPOSURE_NUM; i++) {
			cus_aaa_output[chan_index].ae_output[i].shutter_index = 0xFFFF;
            //cus_aaa_output[chan_index].ae_output[i].shutter_update = 1;
		}
	}

	if (cus_prepare_isp()< 0 ) {
		printf("cus_prepare_isp fail\n");
		return -1;
	}
	amba_img_flow_info.aaa_state = AAA_STATE_PREPARED;
	printf("AAA prepare done.\n");

	return 0;
}


extern void suspend_amage_server();
int do_stop_aaa(void)
{
    suspend_amage_server();
	if(amage_id!=0){
		if( pthread_join(amage_id, NULL)!=0) {
			printf("pthread join fail\n");
		}
		amage_id = 0;
	}
	if (cus_stats_id != 0) {
		cus_stats_exit_flag = 1;
		pthread_join(cus_stats_id, NULL);
		cus_stats_id = 0;
	}
	if (cus_main_id != 0) {
		cus_main_exit_flag = 1;
		pthread_join(cus_main_id, NULL);
		cus_main_id = 0;
	}
	img_lib_deinit_config_t deinit_cfg;
	if (img_lib_deinit(&deinit_cfg) < 0) {
		printf("img_lib_deinit error!\n");
		return -1;
	}
	amba_img_flow_info.aaa_state = AAA_STATE_STOPPED;
	printf("cus:do_stop_aaa\n");
	return 0;
}
static int init_param(int argc, char **argv)
{
	int ch;
	int option_index = 0;
	opterr = 0;
	while ((ch = getopt_long(argc, argv, short_options, long_options, &option_index)) != -1) {
		switch (ch) {
#if 0
		case 'a':
			amage_enable = 1;
			break;
#endif
		default:
		    printf("unknown option %c\n", ch);
		    return -1;
		}
	}
	return 0;
}

int cus_img_flow(int fd_iav)
{
	int retry = 3;
	memset(&amba_img_flow_info, 0, sizeof(amba_img_flow_info));
	amba_img_flow_info.fd_iav = fd_iav;
	amba_img_flow_info.aaa_state = AAA_STATE_STOPPED;
	amba_img_flow_info.wait_aaa = 1;
	if(init_aaa_flow_sem()<0){
		return -1;
	}
	if (init_netlink(fd_iav) < 0) {
		printf("init_netlink\n");
		return -3;
	}
	while (amba_img_flow_info.wait_aaa) {
		if (0 != wait_aaa_flow_sem(0)) {
			printf("can't wait sem from netlink loop\n");
			--retry;
			if (retry == 0) {
				printf("reach max retry times, break loop\n");
				break;
			}
		} else {
			break;
		}
	//	usleep(30000);
		if (amba_img_flow_info.aaa_state == AAA_STATE_STARTED) {
			break;
		}
	}
	amba_img_flow_info.wait_aaa = 0;
	if (amba_img_flow_info.aaa_state != AAA_STATE_STARTED) {
		return -4;
	}
	return 0;
}
int cus_destroy_flow(void)
{
	int ret = 0;
	if (amba_img_flow_info.wait_aaa) {
		amba_img_flow_info.wait_aaa = 0;
		signal_aaa_flow_sem();
	}

	if ((ret = send_image_msg_stop_aaa()) < 0) {
		printf("stop_aaa_task\n");
		ret = -1;
	}
	deinit_netlink();

	return ret;
}
static void sigstop(int signo)
{
	cus_destroy_flow();
	close(fd_iav);
	exit(1);
}

static void sig_setoption(int signo)
{

    switch(signo)
    {
        case SIGUSR1:
        	// do something test here
            break;
    }
}


int main(int argc, char **argv)
{
	signal(SIGINT, sigstop);
	signal(SIGQUIT, sigstop);
	signal(SIGTERM, sigstop);

    signal(SIGUSR1, sig_setoption);

	// printf("customer_loop -a to enable amage_srv.\n");

//	amage_enable = 0;
	if (init_param(argc, argv) < 0) {
		return -1;
	}
	if ((fd_iav = open("/dev/iav", O_RDWR, 0)) < 0) {
		perror("open /dev/iav");
		return -1;
	}

	if(cus_img_flow(fd_iav)<0){
		return -1;
	}
#if 0
	char key =getchar();
	process_key(key);
#endif

	while (1) {
		usleep(33*1000);
	}


	return 0;
}
