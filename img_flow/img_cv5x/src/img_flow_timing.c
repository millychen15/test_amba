/*******************************************************************************
  * img_flow_timing.c
  *
  * History:
  *    2020/08/27 - [Teng Huang] created file
  *	   2021/04/28 - [Paul Chen] modify the method of getting raw_offset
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

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <fcntl.h>
#include "unistd.h"
#include "iav_ioctl.h"
#include "ambas_imgproc_arch.h"
#include "AmbaDSP_ImgUtility.h"

#include "img_struct_arch.h"
#include "img_api_arch.h"
#include "img_flow_func.h"

#include "time.h"
#include <sched.h>
#include "math.h"
#include <sys/ioctl.h>
#include <pthread.h>

#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif

enum {
	TIMING_SHUTTER_AND_GAIN_UPx2 = 0,
	TIMING_SHUTTER_AND_GAIN_UPx4,
	TIMING_SHUTTER_AND_GAIN_DOWNx2,
	TIMING_SHUTTER_AND_GAIN_DOWNx4,
};

enum {
	TIMING_MOVE_BEGIN = 0,
	TIMING_MOVE_SHUTTER_L,
	TIMING_MOVE_OFFSET1,
	TIMING_MOVE_SHUTTER_M,
	TIMING_MOVE_OFFSET2,
	TIMING_MOVE_SHUTTER_S,
	TIMING_MOVE_AGC0,
	TIMING_MOVE_AGC1,
	TIMING_MOVE_AGC2,
	TIMING_MOVE_DGAIN0,
	TIMING_MOVE_DGAIN1,
	TIMING_MOVE_DGAIN2,
	TIMING_MOVE_OFFSET1_MINUS_1,
	TIMING_MOVE_OFFSET1_MINUS_2,
	TIMING_MOVE_END,
};

////////params
static int assigned_channel_id = 0;//0: channel 0; 1: channel 1; ... if assigned_channel_id >=vin_channel_num, it will print all channel;
static u32 shutter_info_l = 120;
static u32 shutter_info_m = 30;
static u32 shutter_info_s = 12;
static u32 gain_db = 6;
//static int method = TIMING_SHUTTER_AND_GAIN_UPx2;
static int long_pad = 0;
static int short_pad = 2;
static u32 dgain_shift = 1;

static int frame_group_num = 20;
static int repeat_times = 10;
static int hdr_long_offset = 0;
static int hdr_short1_offset = 0;
static int hdr_short2_offset = 0;

/////////////////////////////////////////////////////////////////////
//used to check ae timing when flash bug happened in linear mode
////////////////////////////////////////////////////////////////////
static struct timeval start_tv = {0};
static int started = 0;
static u8 exit_flag =0;
static int frame_n=0;
static ik_execute_container_t tt_execute_info = {0};
static u32 luma_array[400];
static u32 rgb_luma_array[400];
static u32 rb_ratio_array[400];
static u32 g_luma_l_array[400];
static u32 g_luma_m_array[400];
static u32 g_luma_s_array[400];
static hdr_sensor_gp_t tt_sensor_gp;
static struct img_statistics g_aaa_stats_data;
static img_stats_data_t img_aaa_stats_data;
static multi_vin_chan_aaa_stats_t mv_chan_aaa_stats;
static img_config_info_t tt_img_cfg_info[IMG_MAX_VIN_CHANNEL_NUM];
static img_vin_info_t tt_img_vin_info[IMG_MAX_VIN_CHANNEL_NUM];
static raw_offset_info_t raw_offset_info = {0};
static int repeat_output[400][12];

extern int img_get_lastest_aaa_stats(int fd_iav,struct img_statistics* p_aaa_data);
extern int parse_aaa_data(struct img_statistics* p_data,img_config_info_t* p_img_cfg,
	multi_vin_chan_aaa_stats_t* p_mv_chan_aaa_stats);
extern int hal_feed_sensor_shutter_agc_gp_info(int fd_iav, hdr_sensor_gp_t *p_sensor_gp, int chan_id,
	struct vindev_wdr_gp_info* p_vindev_wdr_gp);
extern int hal_sensor_get_rhs_and_rawoffset(int fd_iav,aaa_output_t*  p_aaa_output,u32* raw_offset,
	u32* dyna_rhs,int chan_id);

extern const u32 bin2lvl_tbl_128[VIN_HISTOGRAM_BIN_NUM];

static int timing_get_tick(void)
{
	struct timeval tv;

	if(!started){
		started = 1;
		gettimeofday(&start_tv, NULL);
		return 0;
	}
	gettimeofday(&tv, NULL);

	return (1000000 * (tv.tv_sec - start_tv.tv_sec) + (tv.tv_usec - start_tv.tv_usec)) / 1000;
}

static int timing_kbhit(void)
{
	fd_set rfds;
	struct timeval tv;
	int retval;
	FD_ZERO(&rfds);
	FD_SET(0,&rfds);

	tv.tv_sec=1;
	tv.tv_usec=0;
	retval = select(1, &rfds, NULL, NULL, &tv);
	if (retval == -1) {
		perror("select()");
		return -1;
	}else if (retval){
		return 1;
	}

	return 0;
}

static int timing_do_execute(int fd_iav, ik_execute_container_t *p_execute_info, int vin_index)
{
	struct iav_vin_idsp_config vin_idsp_cfg = {0};
	uintptr_t tt_img_user_start;
	u32 tt_buff_size;
	int rval = 0;

	do{
		ik_execute(vin_index, p_execute_info);
		img_get_mem_info(&tt_img_user_start, &tt_buff_size);
		vin_idsp_cfg.apply_map = IAV_APPLY_NONE;
		vin_idsp_cfg.idsp_cfg.chan_id = vin_index;
		vin_idsp_cfg.idsp_cfg.cfg_map = (1<<0);
		vin_idsp_cfg.idsp_cfg.iso_cfg.ik_id = p_execute_info->ik_id;
		vin_idsp_cfg.idsp_cfg.iso_cfg.iso_addr_offset = (uintptr)p_execute_info->p_flow_ctrl - tt_img_user_start;
		memcpy(vin_idsp_cfg.idsp_cfg.hdr_cfg.raw_offset, raw_offset_info.offset, MAX_EXPOSURE_NUM*sizeof(u32));
		vin_idsp_cfg.idsp_cfg.hdr_cfg.expo_num = tt_img_cfg_info[vin_index].expo_num;
		vin_idsp_cfg.idsp_cfg.cfg_map |= IDSP_CFG_TYPE_HDR;
		vin_idsp_cfg.apply_map |= IAV_APPLY_IDSP_CFG;
	    if(hal_feed_sensor_shutter_agc_gp_info(fd_iav, &tt_sensor_gp, vin_index, &vin_idsp_cfg.vin_cfg) < 0){
			IFA_ERROR("hal_feed_sensor_shutter_agc_gp_info\n");
			rval = -1;
			break;
		}
		vin_idsp_cfg.apply_map |=IAV_APPLY_VIN_CFG;
	    if(ioctl(fd_iav, IAV_IOC_SET_VIN_IDSP_CFG, &vin_idsp_cfg)<0){
	        perror("IAV_IOC_SET_VIN_IDSP_CFG");
	        rval = -1;
			break;
	    }
	}while(0);

    return rval;
}

static void timing_prepare_to_get_statistics( struct img_statistics* p_stat,img_stats_data_t* p_img_aaa_stats_data)
{
	memset(p_stat, 0, sizeof(struct img_statistics));
	memset(p_img_aaa_stats_data, 0, sizeof(img_stats_data_t));

	p_stat->cfa_statis= (void*)p_img_aaa_stats_data->cfa_stat;
	p_stat->rgb_statis = (void*)p_img_aaa_stats_data->rgb_stat;
	p_stat->vin_statis = (void*)p_img_aaa_stats_data->vin_stat;
	p_stat->sensor_statis = (void*)p_img_aaa_stats_data->sensor_hist_stat;

	p_stat->cfa_data_valid = p_img_aaa_stats_data->cfa_stat_valid;
	p_stat->rgb_data_valid = p_img_aaa_stats_data->rgb_stat_valid;
	p_stat->vin_data_valid = p_img_aaa_stats_data->vin_stat_valid;
	p_stat->sensor_data_valid =p_img_aaa_stats_data->sensor_hist_valid;
}

static int timing_reset_delays_to_iav(int fd_iav, int vin_chan_num)
{
	int i=0;
	u32 aaa_flow_type;
	struct iav_vin_idsp_delay_info iav_delay_info;
	memset (&iav_delay_info, 0, sizeof(struct iav_vin_idsp_delay_info));

	for(int chan_idx=0; chan_idx < vin_chan_num; chan_idx++)
	{
		aaa_flow_type = tt_img_cfg_info[chan_idx].amba_aaa_flow_type;
		if (tt_img_cfg_info[chan_idx].sensor_ctrl){
			iav_delay_info.vin.sht_agc[chan_idx].vsrc_id = tt_img_cfg_info[chan_idx].vsrc_id;
			if (aaa_flow_type == AMBA_AAA_FLOW_FOR_LINEAR ||aaa_flow_type == AMBA_AAA_FLOW_FOR_AR_BUILDIN_WDR) {
				iav_delay_info.vin.sht_agc[chan_idx].shutter_delays[0] = 0;
				iav_delay_info.vin.sht_agc[chan_idx].again_delays[0] = 0;
			} else {
				for (i = 0; i < MAX_EXPOSURE_NUM; ++i){
					iav_delay_info.vin.sht_agc[chan_idx].shutter_delays[i] = 0;
					iav_delay_info.vin.sht_agc[chan_idx].again_delays[i] = 0;
					iav_delay_info.vin.sht_agc[chan_idx].dgain_delays[i] = 0;
				}
			}
			iav_delay_info.vin.sht_agc[chan_idx].max_exposure_num=MAX_EXPOSURE_NUM;
		}
		if (aaa_flow_type == AMBA_AAA_FLOW_FOR_LINEAR ||aaa_flow_type == AMBA_AAA_FLOW_FOR_AR_BUILDIN_WDR) {
			iav_delay_info.idsp.delay[chan_idx] = 0;
		} else {
			iav_delay_info.idsp.delay[chan_idx] = 0;
		}
	}

	if (ioctl(fd_iav, IAV_IOC_SET_VIN_IDSP_DELAY_INFO, &iav_delay_info) < 0) {
		perror("IAV_IOC_SET_VIN_IDSP_DELAY_INFO error");
		return -1;
	}

	return 0;
}

static int ae_timing_calc_raw_offset(u32 expo_num,u32 aaa_flow_type,u32* p_shutter_index,u32* raw_offset)
{
	u8 use_dcg_vs = (aaa_flow_type == AMBA_AAA_FLOW_FOR_DUAL_GAIN_VS_HDR);
	u8 offset_mode = ((long_pad < 0) ||(short_pad< 0))? 0 : 1;
	u32 shutter_index[3]={0};
	if ( offset_mode == 0 ){
		/* use constant static sensor offsets	*/
		printf("please check the offset when it is constant static sensor\n");
		usleep(10*1000*1000);
		raw_offset[0] = hdr_long_offset;
		raw_offset[1] = hdr_short1_offset;
		raw_offset[2] = hdr_short2_offset;
	} else {
		/* use dynamic sensor offsets	 */
		shutter_index[0]= p_shutter_index[0];
		shutter_index[1]= p_shutter_index[1];
		shutter_index[2]= p_shutter_index[2];

		raw_offset[0] = expo_num * long_pad;
		raw_offset[1] = use_dcg_vs? (1 + raw_offset[0]) : ((shutter_index[1] + short_pad) * expo_num + 1 + raw_offset[0]);
		raw_offset[2] = (shutter_index[2] + short_pad) * expo_num + 1 + raw_offset[1];
	}
	return 0;
}

static int timing_query_offset(int fd_iav, aaa_output_t* p_aaa_output, u32* raw_offset, u32* dyna_rhs, int chan_idx)
{
	if(p_aaa_output == NULL||p_aaa_output == NULL||p_aaa_output == NULL){
		printf("the input of timing query offset error!\n");
		return -1;
	}
	if(hal_sensor_get_rhs_and_rawoffset(fd_iav, p_aaa_output,raw_offset,dyna_rhs,chan_idx)<0){
		printf("hal_sensor_get_rhs_and_rawoffset failed\n");
		return -1;
	}

	return 0;
}

static void timing_get_luma_stat(int fd_iav,u32 *luma,u32 *rgb_luma,u32 *g_luma,u32 *rb_ratio,int chan_idx)
{
	int expo_num = tt_img_cfg_info[chan_idx].expo_num;
	if(img_get_lastest_aaa_stats(fd_iav,&g_aaa_stats_data)<0){
		return;
	}
	if(parse_aaa_data(&g_aaa_stats_data, tt_img_cfg_info, &mv_chan_aaa_stats)<0){
		printf("t =%d,parse aaa data fails\n",timing_get_tick());
		return;
	}

	int tile_num =mv_chan_aaa_stats.chan_aaa_stats[chan_idx].tile_config_info.ae_tile;
	int i=0, j=0;
	u32 luma_sum =0,rgb_luma_sum=0;
	u64 r_sum = 0, b_sum = 0;
	u64 g_sum[MAX_EXPOSURE_NUM] = {0};
	u64 g_num_sum[MAX_EXPOSURE_NUM] = {0};
	for(i = 0; i < tile_num; i++) {
		luma_sum += mv_chan_aaa_stats.chan_aaa_stats[chan_idx].img_aaa_stats.normal_stats.ae_info[i].lin_y;
		rgb_luma_sum += mv_chan_aaa_stats.chan_aaa_stats[chan_idx].img_aaa_stats.normal_stats.ae_info[i].non_lin_y;
	}
	for(i = 0; i < 128; i++) {
		r_sum += mv_chan_aaa_stats.chan_aaa_stats[chan_idx].img_aaa_stats.vin_hist_info[expo_num-1].hist_bin_r[i] * (bin2lvl_tbl_128[i] >> 4);
		b_sum += mv_chan_aaa_stats.chan_aaa_stats[chan_idx].img_aaa_stats.vin_hist_info[expo_num-1].hist_bin_b[i] * (bin2lvl_tbl_128[i] >> 4);
		for(j = 0; j < expo_num; j++)
		{
			g_sum[j] += mv_chan_aaa_stats.chan_aaa_stats[chan_idx].img_aaa_stats.vin_hist_info[j].hist_bin_g[i] * (bin2lvl_tbl_128[i] >> 4);
			g_num_sum[j] += mv_chan_aaa_stats.chan_aaa_stats[chan_idx].img_aaa_stats.vin_hist_info[j].hist_bin_g[i];
		}
	}
	*luma=luma_sum/tile_num;
	*rgb_luma =rgb_luma_sum /tile_num;
	for(j = 0; j < expo_num; j++)
	{
		if(g_num_sum[j])
			g_luma[j] = (g_sum[j] << 3) / g_num_sum[j];//10bit
		else
			g_luma[j] = ~0;
	}
	if(b_sum)
		*rb_ratio = (r_sum << 10) / b_sum;
	else
		*rb_ratio = ~0;
}

void timing_apply_cmd(int fd_iav,u32 expo_num,u32 aaa_flow_type,int group_idx,int chan_idx, int repeat_idx, u8 is_dyna_rhs)
{
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_BEGIN)){
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_BEGIN\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_SHUTTER_L)){
		tt_sensor_gp.shutter_gp.shutter_info[0] = tt_sensor_gp.shutter_gp.shutter_info[0]<<2;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_SHUTTER_L\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_OFFSET1)){
		tt_sensor_gp.shutter_gp.shutter_info[1] = tt_sensor_gp.shutter_gp.shutter_info[1]<<2;
		if(is_dyna_rhs){
			aaa_output_t aaa_output;
			u32 dyna_rhs[MAX_EXPOSURE_NUM]={0};
			timing_query_offset(fd_iav, &aaa_output, raw_offset_info.offset, dyna_rhs, chan_idx);
		}else{
			ae_timing_calc_raw_offset(expo_num,aaa_flow_type,tt_sensor_gp.shutter_gp.shutter_info,raw_offset_info.offset);
		}
		tt_sensor_gp.shutter_gp.shutter_info[1] = tt_sensor_gp.shutter_gp.shutter_info[1]>>2;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_OFFSET1\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_SHUTTER_M)){
		tt_sensor_gp.shutter_gp.shutter_info[1] = tt_sensor_gp.shutter_gp.shutter_info[1]<<2;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_SHUTTER_M\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_OFFSET2)){
		tt_sensor_gp.shutter_gp.shutter_info[2] = tt_sensor_gp.shutter_gp.shutter_info[2]<<2;
		if(is_dyna_rhs){
			aaa_output_t aaa_output;
			u32 dyna_rhs[MAX_EXPOSURE_NUM]={0};
			timing_query_offset(fd_iav, &aaa_output, raw_offset_info.offset, dyna_rhs, chan_idx);
		}else{
			ae_timing_calc_raw_offset(expo_num,aaa_flow_type,tt_sensor_gp.shutter_gp.shutter_info,raw_offset_info.offset);
		}
		tt_sensor_gp.shutter_gp.shutter_info[2] = tt_sensor_gp.shutter_gp.shutter_info[2]>>2;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_OFFSET1\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_SHUTTER_S)){
		tt_sensor_gp.shutter_gp.shutter_info[2] = tt_sensor_gp.shutter_gp.shutter_info[2]<<2;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_SHUTTER_S\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_AGC0)){
		tt_sensor_gp.agc_gp.gain_info[0] = (gain_db<<24)/tt_img_vin_info[chan_idx].aaa_info.agc_step;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_AGC0\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_AGC1)){
		tt_sensor_gp.agc_gp.gain_info[1] = (gain_db<<24)/tt_img_vin_info[chan_idx].aaa_info.agc_step;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_AGC1\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_AGC2)){
		tt_sensor_gp.agc_gp.gain_info[2] = (gain_db<<24)/tt_img_vin_info[chan_idx].aaa_info.agc_step;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_AGC2\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_DGAIN0)){
		ik_frontend_wb_gain_t fe_wb;
		ik_get_exp0_frontend_wb_gain(chan_idx,&fe_wb);
		fe_wb.r_gain<<=dgain_shift;
		fe_wb.g_gain<<=dgain_shift;
		fe_wb.b_gain<<=dgain_shift;
		ik_set_exp0_frontend_wb_gain(chan_idx,&fe_wb);
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_DGAIN0\n",timing_get_tick(),frame_n);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_DGAIN1)){
		ik_frontend_wb_gain_t fe_wb;
		ik_get_exp1_frontend_wb_gain(chan_idx,&fe_wb);
		fe_wb.r_gain<<=dgain_shift;
		fe_wb.g_gain<<=dgain_shift;
		fe_wb.b_gain<<=dgain_shift;
		ik_set_exp1_frontend_wb_gain(chan_idx,&fe_wb);
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_DGAIN1\n",timing_get_tick(),frame_n);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_DGAIN2)){
		ik_frontend_wb_gain_t fe_wb;
		ik_get_exp2_frontend_wb_gain(chan_idx,&fe_wb);
		fe_wb.r_gain<<=dgain_shift;
		fe_wb.g_gain<<=dgain_shift;
		fe_wb.b_gain<<=dgain_shift;
		ik_set_exp2_frontend_wb_gain(chan_idx,&fe_wb);
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_DGAIN2\n",timing_get_tick(),frame_n);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_OFFSET1_MINUS_1)){
		raw_offset_info.offset[1] -= 1;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_OFFSET1_MINUS_1\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_OFFSET1_MINUS_2)){
		raw_offset_info.offset[2] -= 1;
		if(repeat_idx == 0){
			printf("t=%d,frame =%d,TIMING_MOVE_OFFSET1_MINUS_2\n",timing_get_tick(),frame_n);
			printf("oft = [%d	%d	%d]\n",raw_offset_info.offset[0],raw_offset_info.offset[1],raw_offset_info.offset[2]);
			printf("sht = [%d	%d	%d]\n",tt_sensor_gp.shutter_gp.shutter_info[0],tt_sensor_gp.shutter_gp.shutter_info[1],tt_sensor_gp.shutter_gp.shutter_info[2]);
			printf("agc = [%d	%d	%d]\n",tt_sensor_gp.agc_gp.gain_info[0],tt_sensor_gp.agc_gp.gain_info[1],tt_sensor_gp.agc_gp.gain_info[2]);
		}
	}
	if((frame_n % frame_group_num == 0)&&(group_idx == TIMING_MOVE_END)){
		ik_frontend_wb_gain_t fe_wb;
		ik_get_exp0_frontend_wb_gain(chan_idx,&fe_wb);
		fe_wb.r_gain>>=dgain_shift;
		fe_wb.g_gain>>=dgain_shift;
		fe_wb.b_gain>>=dgain_shift;
		ik_set_exp0_frontend_wb_gain(chan_idx,&fe_wb);
		if (expo_num > 1){
			ik_frontend_wb_gain_t fe_wb;
			ik_get_exp1_frontend_wb_gain(chan_idx,&fe_wb);
			fe_wb.r_gain>>=dgain_shift;
			fe_wb.g_gain>>=dgain_shift;
			fe_wb.b_gain>>=dgain_shift;
			ik_set_exp1_frontend_wb_gain(chan_idx,&fe_wb);
		}
		if (expo_num > 2){
			ik_frontend_wb_gain_t fe_wb;
			ik_get_exp2_frontend_wb_gain(chan_idx,&fe_wb);
			fe_wb.r_gain>>=dgain_shift;
			fe_wb.g_gain>>=dgain_shift;
			fe_wb.b_gain>>=dgain_shift;
			ik_set_exp2_frontend_wb_gain(chan_idx,&fe_wb);
		}
	}
}

static int find_steps(u32* array)
{
	int delay_value = -1;
	int i;
	//for(i = 1; i< frame_group_num; i++){
	//	printf("array = %d\n",array[i]);
	//}
	for(i = 1; i< frame_group_num; i++){
		if ((array[i] > (array[i-1]*21/20))||(array[i] < (array[i-1]*19/20))){
			delay_value = i-1;
			break;
		}
	}
	return delay_value;
}

static void calc_result(u32* luma_arr,u32* rgb_luma_arr,u32* g_luma_l_arr,u32* g_luma_m_arr,
	u32* g_luma_s_arr,u32* rb_ratio_arr,int chan_idx,u8 type, int* output_arr)// type=1,0
{
	rgb_luma_arr = rgb_luma_arr;
	type = type;
	int expo_num;
	//int max_delay = 0;
	//int max_delay_sep[MAX_EXPOSURE_NUM] = {0};
	int shutter_delay[MAX_EXPOSURE_NUM] = {0};
	int agc_delay[MAX_EXPOSURE_NUM] = {0};
	int dgain_delay[MAX_EXPOSURE_NUM] = {0};
	int offset_delay[MAX_EXPOSURE_NUM] = {0};
	//int shutter_out[MAX_EXPOSURE_NUM] = {0};
	//int agc_out[MAX_EXPOSURE_NUM] = {0};
	//int dgain_out[MAX_EXPOSURE_NUM] = {0};
	//int offset_out[MAX_EXPOSURE_NUM] = {0};
	int timing_move_shutter_L_begin_idx, timing_move_shutter_M_begin_idx, timing_move_shutter_S_begin_idx;
	int timing_move_agc0_begin_idx, timing_move_agc1_begin_idx, timing_move_agc2_begin_idx;
	int timing_move_dgain0_begin_idx, timing_move_dgain1_begin_idx, timing_move_dgain2_begin_idx;
	int timing_move_offest0_begin_idx, timing_move_offest1_begin_idx;
	int agc_temp_delay1 = -1, agc_temp_delay2 = -1;
	expo_num = tt_img_cfg_info[chan_idx].expo_num;

	if(expo_num == 1){
		timing_move_shutter_L_begin_idx = frame_group_num*1;
		timing_move_agc0_begin_idx = frame_group_num*2;
		timing_move_dgain0_begin_idx = frame_group_num*3;
		shutter_delay[0] = find_steps(&g_luma_l_arr[timing_move_shutter_L_begin_idx]);
		agc_delay[0] = find_steps(&g_luma_l_arr[timing_move_agc0_begin_idx]);
		dgain_delay[0] = find_steps(&luma_arr[timing_move_dgain0_begin_idx]);
	}else if(expo_num == 2){
		timing_move_shutter_L_begin_idx = frame_group_num*1;
		timing_move_shutter_M_begin_idx = frame_group_num*3;
		timing_move_agc0_begin_idx = frame_group_num*4;
		timing_move_agc1_begin_idx = frame_group_num*5;
		timing_move_dgain0_begin_idx = frame_group_num*6;
		timing_move_dgain1_begin_idx = frame_group_num*7;
		timing_move_offest0_begin_idx = frame_group_num*8;
		shutter_delay[0] = find_steps(&g_luma_l_arr[timing_move_shutter_L_begin_idx]);
		shutter_delay[1] = find_steps(&g_luma_m_arr[timing_move_shutter_M_begin_idx]);
		agc_delay[0] = find_steps(&g_luma_l_arr[timing_move_agc0_begin_idx]);
		agc_delay[1] = find_steps(&g_luma_m_arr[timing_move_agc1_begin_idx]);
		agc_temp_delay1 = find_steps(&g_luma_m_arr[timing_move_agc0_begin_idx]);
		if((agc_delay[1] < 0)&&(agc_temp_delay1 >= 0)){
			agc_delay[1] = agc_temp_delay1;
		}
		dgain_delay[0] = find_steps(&luma_arr[timing_move_dgain0_begin_idx]);
		dgain_delay[1] = find_steps(&luma_arr[timing_move_dgain1_begin_idx]);
		offset_delay[0] = find_steps(&rb_ratio_arr[timing_move_offest0_begin_idx]);
	}else{
		timing_move_shutter_L_begin_idx = frame_group_num*1;
		timing_move_shutter_M_begin_idx = frame_group_num*3;
		timing_move_shutter_S_begin_idx = frame_group_num*5;
		timing_move_agc0_begin_idx = frame_group_num*6;
		timing_move_agc1_begin_idx = frame_group_num*7;
		timing_move_agc2_begin_idx = frame_group_num*8;
		timing_move_dgain0_begin_idx = frame_group_num*9;
		timing_move_dgain1_begin_idx = frame_group_num*10;
		timing_move_dgain2_begin_idx = frame_group_num*11;
		timing_move_offest0_begin_idx = frame_group_num*12;
		timing_move_offest1_begin_idx = frame_group_num*13;
		shutter_delay[0] = find_steps(&g_luma_l_arr[timing_move_shutter_L_begin_idx]);
		shutter_delay[1] = find_steps(&g_luma_m_arr[timing_move_shutter_M_begin_idx]);
		shutter_delay[2] = find_steps(&g_luma_s_arr[timing_move_shutter_S_begin_idx]);
		agc_delay[0] = find_steps(&g_luma_l_arr[timing_move_agc0_begin_idx]);
		agc_delay[1] = find_steps(&g_luma_m_arr[timing_move_agc1_begin_idx]);
		agc_delay[2] = find_steps(&g_luma_s_arr[timing_move_agc2_begin_idx]);
		agc_temp_delay1 = find_steps(&g_luma_m_arr[timing_move_agc0_begin_idx]);
		agc_temp_delay2 = find_steps(&g_luma_s_arr[timing_move_agc0_begin_idx]);
		if((agc_delay[1] < 0)&&(agc_delay[2] < 0)&&(agc_temp_delay1 >= 0)&&(agc_temp_delay2 >= 0)){
			agc_delay[1] = agc_temp_delay1;
			agc_delay[2] = agc_temp_delay2;
		}
		dgain_delay[0] = find_steps(&luma_arr[timing_move_dgain0_begin_idx]);
		dgain_delay[1] = find_steps(&luma_arr[timing_move_dgain1_begin_idx]);
		dgain_delay[2] = find_steps(&luma_arr[timing_move_dgain2_begin_idx]);
		offset_delay[0] = find_steps(&rb_ratio_arr[timing_move_offest0_begin_idx]);
		offset_delay[1] = find_steps(&rb_ratio_arr[timing_move_offest1_begin_idx]);
	}

	output_arr[0] = shutter_delay[0];
	output_arr[1] = shutter_delay[1];
	output_arr[2] = shutter_delay[2];
	output_arr[3] = agc_delay[0];
	output_arr[4] = agc_delay[1];
	output_arr[5] = agc_delay[2];
	output_arr[6] = dgain_delay[0];
	output_arr[7] = dgain_delay[1];
	output_arr[8] = dgain_delay[2];
	output_arr[9] = offset_delay[0];
	output_arr[10] = offset_delay[1];
	output_arr[11] = offset_delay[2];

	/*
	printf("\npls modify shutter_delay,agc_delay,dgain_delay and offset_delay(HDR if need) in xxx(sensor)_aeb_param.c\n\n");
	printf("\n****************************************************************\n");
	printf("\n****************************************************************\n");
	printf("@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");
	printf("@	max_delay				= %d				\n", max_delay);
	printf("@	shutter(HDR{shutter,shutter,shutter}) 	= %d    %d    %d	\n", shutter_out[0],shutter_out[1],shutter_out[2]);
	printf("@	agc(HDR{agc,agc,agc})			= %d    %d    %d	\n", agc_out[0],agc_out[1],agc_out[2]);
	printf("@	dgain(HDR{dgain,dgain,dgain}) 		= %d    %d    %d	\n", dgain_out[0],dgain_out[1],dgain_out[2]);
	printf("@	{offset,offset,offset} 			= %d    %d    %d	\n", offset_out[0],offset_out[1],offset_out[2]);
	printf("@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");
	printf("\n****************************************************************\n");
	printf("\n****************************************************************\n");*/

}

int calc_consistency(int output_arr[][12])
{
	int avg_arr[12];
	int sum = 0;
	int most_times = 0;
	int is_all_same = 1;
	for(int j=0; j<12; j++)
	{
		sum = 0;
		for(int i=0; i<repeat_times; i++)
		{
			sum = sum + output_arr[i][j];
		}
		avg_arr[j] = sum / repeat_times;
	}

	for(int i=0; i<repeat_times; i++)
	{
		for(int j=0; j<12; j++)
		{
			if (avg_arr[j] != output_arr[i][j])
				is_all_same = 0;
		}
		most_times = most_times + is_all_same;
	}
	printf("The avg result of %d times as below\n",repeat_times);

	printf("shutter_delay = %d	  %d	%d	@\n", avg_arr[0],avg_arr[1],avg_arr[2]);
	printf("agc_delay     = %d	  %d	%d	@\n", avg_arr[3],avg_arr[4],avg_arr[5]);
	printf("dgain_delay   = %d	  %d	%d	@\n", avg_arr[6],avg_arr[7],avg_arr[8]);
	printf("offset_delay  = %d	  %d	%d	@\n", avg_arr[9],avg_arr[10],avg_arr[11]);

	printf("Its occur_frequency is [%d/%d]\n",most_times,repeat_times);
	return 0;
}

int calc_3a_timing(int fd_iav,img_config_info_t* p_img_cfg,img_vin_info_t* p_vin_info,int vin_channel_num)
{
	int chan_idx;
	int chan_idx_begin, chan_idx_end;
	int group_idx;
	u32 expo_num,aaa_flow_type;

	u32 i;
	memcpy(tt_img_cfg_info,p_img_cfg,4*sizeof(img_config_info_t));
	memcpy(tt_img_vin_info,p_vin_info,4*sizeof(img_vin_info_t));
	printf("waiting 3\n");
	usleep(1000*1000);
	printf("waiting 2\n");
	usleep(1000*1000);
	printf("waiting 1\n");
	usleep(1000*1000);
	int enable[4] = {0};
	img_enable_awb(enable,UPDATE_ALL_VIN_CHANS);
	img_enable_ae(enable,UPDATE_ALL_VIN_CHANS);
	img_enable_adj(enable,UPDATE_ALL_VIN_CHANS);
	printf("ae,awb and adj are disabled now!\n\n");
	usleep(1000*1000);
	timing_reset_delays_to_iav(fd_iav,vin_channel_num);

	if(assigned_channel_id >= vin_channel_num)
	{
		chan_idx_begin = 0;
		chan_idx_end = vin_channel_num;
	}else{
		chan_idx_begin = assigned_channel_id;
		chan_idx_end = chan_idx_begin + 1;
	}
	for(chan_idx = chan_idx_begin; chan_idx < chan_idx_end; chan_idx++)
	{
		for(int repeat_id = 0;repeat_id < repeat_times; repeat_id++){
			usleep(100*1000);
			tt_sensor_gp.expo_num = tt_img_cfg_info[chan_idx].expo_num;
			tt_sensor_gp.shutter_gp.shutter_info[0] = shutter_info_l;
			tt_sensor_gp.shutter_gp.shutter_info[1] = shutter_info_m;
			tt_sensor_gp.shutter_gp.shutter_info[2] = shutter_info_s;
			tt_sensor_gp.agc_gp.gain_info[0] = 0;
			tt_sensor_gp.agc_gp.gain_info[1] = 0;
			tt_sensor_gp.agc_gp.gain_info[2] = 0;

			if(p_img_cfg->is_dyna_rhs){
				aaa_output_t aaa_output;
				u32 dyna_rhs[MAX_EXPOSURE_NUM]={0};
				timing_query_offset(fd_iav, &aaa_output, raw_offset_info.offset, dyna_rhs, chan_idx);
			}else{
				ae_timing_calc_raw_offset(tt_img_cfg_info[chan_idx].expo_num,tt_img_cfg_info[chan_idx].amba_aaa_flow_type,
					tt_sensor_gp.shutter_gp.shutter_info,raw_offset_info.offset);
			}

			timing_do_execute(fd_iav, &tt_execute_info, chan_idx);
			timing_prepare_to_get_statistics(&g_aaa_stats_data,&img_aaa_stats_data);
			usleep(1000*1000);
			if(repeat_id == 0){//before timing
				printf("set sensor agc =0,shutter row =[%d	%d	%d]\n",shutter_info_l,shutter_info_m,shutter_info_s);
				printf("raw_offset_info.offset[0] = %d\n",raw_offset_info.offset[0]);
				printf("raw_offset_info.offset[1] = %d\n",raw_offset_info.offset[1]);
				printf("raw_offset_info.offset[2] = %d\n",raw_offset_info.offset[2]);
				printf("make luma<150~700> or rgb_luma<20~80>; press 'g' to start\n");
				while(1)
				{
					u32 curr_luma =0,curr_rgb_luma =0,curr_rb_ratio = 0;
					u32 curr_g_luma[MAX_EXPOSURE_NUM]={0};
					timing_get_luma_stat(fd_iav,&curr_luma,&curr_rgb_luma,curr_g_luma,&curr_rb_ratio,chan_idx);
					printf("luma=%d,rgb luma =%d,",curr_luma,curr_rgb_luma);
					for(i=0; i< tt_img_cfg_info[chan_idx].expo_num; i++)
					{
						printf("g_luma%d = %d,", i, curr_g_luma[i]);
					}
					printf("rb_ratio=%u\n",curr_rb_ratio);
					if(timing_kbhit()){
						char key =getchar();
						if(key =='g')
							break;
					}
				}
				printf("\n\n\n >>>>>>>ae timing test start now!!!<<<<<\n\n");
			}
			while(!exit_flag)
			{
				u32 luma =0,rgb_luma =0,rb_ratio = 0;
				u32 g_luma[MAX_EXPOSURE_NUM]={0};
				if(tt_img_cfg_info[chan_idx].expo_num == 1){//linear or build-in
					switch(frame_n / frame_group_num){
						case 0: group_idx = TIMING_MOVE_BEGIN; break;
						case 1: group_idx = TIMING_MOVE_SHUTTER_L; break;
						case 2: group_idx = TIMING_MOVE_AGC0; break;
						case 3: group_idx = TIMING_MOVE_DGAIN0; break;
						default: group_idx = TIMING_MOVE_END; break;
					}
				}else if(tt_img_cfg_info[chan_idx].expo_num == 2){//2x hdr
					switch(frame_n / frame_group_num){
						case 0: group_idx = TIMING_MOVE_BEGIN; break;
						case 1: group_idx = TIMING_MOVE_SHUTTER_L; break;
						case 2: group_idx = TIMING_MOVE_OFFSET1; break;
						case 3: group_idx = TIMING_MOVE_SHUTTER_M; break;
						case 4: group_idx = TIMING_MOVE_AGC0; break;
						case 5: group_idx = TIMING_MOVE_AGC1; break;
						case 6: group_idx = TIMING_MOVE_DGAIN0; break;
						case 7: group_idx = TIMING_MOVE_DGAIN1; break;
						case 8: group_idx = TIMING_MOVE_OFFSET1_MINUS_1; break;
						default: group_idx = TIMING_MOVE_END; break;
					}
				}else{//3x hdr
					group_idx = frame_n / frame_group_num;
				}
				timing_get_luma_stat(fd_iav,&luma,&rgb_luma,g_luma,&rb_ratio,chan_idx);
				luma_array[frame_n] =luma;
				rgb_luma_array[frame_n]=rgb_luma;
				rb_ratio_array[frame_n]=rb_ratio;
				g_luma_l_array[frame_n]=g_luma[0];
				g_luma_m_array[frame_n]=g_luma[1];
				g_luma_s_array[frame_n]=g_luma[2];
				if(repeat_id == 0){
					printf("timing===>frame_n =%d,current luma=%d,rgb luma =%d,",frame_n,luma,rgb_luma);
					for(i=0; i< tt_img_cfg_info[chan_idx].expo_num; i++){
						printf("g_luma%d = %d,", i, g_luma[i]);
					}
					printf("rb_ratio=%u\n",rb_ratio);
				}
				expo_num = tt_img_cfg_info[chan_idx].expo_num;
				aaa_flow_type = tt_img_cfg_info[chan_idx].amba_aaa_flow_type;
				timing_apply_cmd(fd_iav,expo_num,aaa_flow_type,group_idx,chan_idx,repeat_id, p_img_cfg->is_dyna_rhs);
				timing_do_execute(fd_iav, &tt_execute_info, chan_idx);
				frame_n++;
				if(group_idx == TIMING_MOVE_END){
					exit_flag =1;
				}
			}
			exit_flag =0;
			frame_n =0;
			calc_result(luma_array, rgb_luma_array, g_luma_l_array, g_luma_m_array, g_luma_s_array, rb_ratio_array, chan_idx, 0, repeat_output[repeat_id]);
			printf("waiting...............[%d/%d]\n",repeat_id+1,repeat_times);
		}
		calc_consistency(repeat_output);
		printf("timing calcalating....\n");
	}
	return 0;
}

