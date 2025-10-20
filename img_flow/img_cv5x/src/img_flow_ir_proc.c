/*
 * ir_proc.c
 *
 * History:
 *    Author: Teng Huang <thuang@ambarella.com>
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

#include <string.h>
#include <malloc.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <fcntl.h>
#include <unistd.h>
#include <math.h>
#include <pthread.h>

#include "basetypes.h"
#include "ambas_imgproc_arch.h"
#include "ambas_imgproc_ioctl_arch.h"
#include "img_struct_arch.h"
#include "img_api_arch.h"
#include "iav_ioctl.h"
#include "img_flow_func.h"

#define IR_PROC_AUTO_KNEE_ENABLE 0
#define IR_PROC_ADJ_SATURATION_ENABLE 0
#define IR_HIGH_LIGHT_BIN_INDEX (VIN_HISTOGRAM_BIN_NUM>>1)

typedef struct{
	u32 ir_avg;
	u32 normal_avg;
	u32 ir_high_avg;
	u32 shutter_index;
	u32 agc_index;
	int cal_normal_div_agc;
	int cal_ir_div_agc;
	u32 reserved[5];
}ir_info_summary_t;

typedef struct{
	u32 shutter_index;
	u32 agc_index;
	u8 tile_row;
	u8 tile_col;
	u8 reserved[6];
	u32 revert_lin_y[MAX_AE_TILE_NUM];
}mono_info_summary_t;

extern void wait_irq_count(int num);
extern int img_get_lastest_aaa_stats(int fd_iav,struct img_statistics* p_aaa_data);
extern int parse_aaa_data(struct img_statistics* p_data,img_config_info_t* p_img_cfg,
	multi_vin_chan_aaa_stats_t* p_mv_chan_aaa_stats);
extern int hal_get_vsrc_id(int chan_idx, int* vsrc_idx);
extern int hal_get_vsrc_ctx(int chan_idx, int* vsrc_ctx);

static struct img_statistics g_aaa_stats_data;
static img_stats_data_t img_aaa_stats_data;
static multi_vin_chan_aaa_stats_t mv_chan_aaa_stats;
int (*led_dev_op)(int chan_id, u8 op, void *ptr);

void *g_ptr = NULL;
u8 exit_ir_proc_loop_flag =0;
static int manual_set_status[IMG_MAX_VIN_CHANNEL_NUM] = {0};
static int curr_day_to_night_threshold[IMG_MAX_VIN_CHANNEL_NUM] = {0};
static int curr_night_to_day_threshold[IMG_MAX_VIN_CHANNEL_NUM] = {0};
static int ir_status_integral_times[IMG_MAX_VIN_CHANNEL_NUM] = {0};//consecutive times for ir_status switching
static int normal_div_agc_integral[IMG_MAX_VIN_CHANNEL_NUM] = {0};//rgb channel integrated intensity
static int day_to_night_intergral_times_rgb[IMG_MAX_VIN_CHANNEL_NUM] = {0};//consecutive times for rgb sensor
static int night_to_day_intergral_times_rgb[IMG_MAX_VIN_CHANNEL_NUM] = {0};//consecutive times for rgb sensor

static inline double cal_agc_gain(u32 agc_index, u32 agc_step)
{
	double agc_step_double = (double)agc_step / (pow(2, 24));
	double cal_agc_gain = pow(10, (agc_step_double * ((double)agc_index / 20)));
	return cal_agc_gain;
}

int adj_set_ir_proc_status(u8 status, int chan_id)
{
	manual_set_status[chan_id] = status;
	return 0;
}

int adj_set_ir_proc_threshold(int day_to_night_threshold, int night_to_day_threshold, int chan_id)
{
	curr_day_to_night_threshold[chan_id] = day_to_night_threshold;
	curr_night_to_day_threshold[chan_id] = night_to_day_threshold;
	return 0;
}

static void prepare_to_get_statistics(struct img_statistics *p_stat,
	img_stats_data_t *p_img_aaa_stats_data)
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
	p_stat->sensor_data_valid = p_img_aaa_stats_data->sensor_hist_valid;
}

static void cal_ir_rgb_avg(chan_aaa_stats_t* p_stat,
	ir_info_summary_t* p_ir_info_sum, u32 agc_step)
{
	int i=0;
	int normal_cal_sum = 0, normal_num_sum = 0, normal_avg = 0;
	int ir_cal_sum = 0, ir_num_sum = 0, ir_avg = 0;
	int ir_high_cal_sum = 0, ir_high_num_sum = 0, ir_high_avg = 0;
	int r_count = 0, g_count = 0, b_count = 0, ir_count = 0;
	int diff_count = 0;
	double cal_d_agc;
	double cal_d_normal_div_agc = 1.0;
	double cal_d_ir_div_agc = 1.0;
	double cal_d_normal_div_agc_div_shutter = 1.0;
	double cal_d_ir_div_agc_div_shutter = 1.0;

	for (i = 0; i < (int)VIN_HISTOGRAM_BIN_NUM; i++){//long frame
		normal_cal_sum = normal_cal_sum + (i + 1) * p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_g[i];
		normal_num_sum = normal_num_sum + p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_g[i];
		ir_cal_sum = ir_cal_sum + (i + 1) * p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_ir[i];
		ir_num_sum = ir_num_sum + p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_ir[i];
		if(i >= (int)IR_HIGH_LIGHT_BIN_INDEX){
			ir_high_cal_sum = ir_high_cal_sum + (i + 1) * p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_ir[i];
			ir_high_num_sum = ir_high_num_sum + p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_ir[i];
		}
		r_count = r_count + p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_r[i];
		g_count = g_count + p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_g[i];
		b_count = b_count + p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_b[i];
		ir_count = ir_count + p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_ir[i];
		diff_count = diff_count + ABS((p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_g[i] / 2048)
			- (p_stat->img_aaa_stats.vin_hist_info[0].hist_bin_ir[i] / 1024));
	}

	if (normal_num_sum == 0 || ir_num_sum == 0) {
		IFA_ERROR("Invalid sum value! normal_num_sum = %d, ir_num_sum = %d\n", normal_num_sum, ir_num_sum);
		return;
	}
	normal_avg = 8L * (long)normal_cal_sum / (long)normal_num_sum;
	ir_avg = 8L * (long)ir_cal_sum / (long)ir_num_sum;
	ir_high_avg = 8L * (long)ir_high_cal_sum / (long)ir_num_sum;
	p_ir_info_sum->ir_avg = ir_avg;
	p_ir_info_sum->normal_avg = (normal_avg <= ir_avg) ? 0 : (normal_avg - ir_avg);
	p_ir_info_sum->ir_high_avg = ir_high_avg;
	cal_d_agc = cal_agc_gain(p_ir_info_sum->agc_index, agc_step);

	if(cal_d_agc != 0){
		cal_d_normal_div_agc= ((double)p_ir_info_sum->normal_avg) * 512 / cal_d_agc;
		cal_d_ir_div_agc=((double)p_ir_info_sum->ir_high_avg) * 512 / cal_d_agc;
	}
	if(p_ir_info_sum->shutter_index != 0){
		cal_d_normal_div_agc_div_shutter = cal_d_normal_div_agc * 1100 / p_ir_info_sum->shutter_index;
		cal_d_ir_div_agc_div_shutter = cal_d_ir_div_agc * 1100 / p_ir_info_sum->shutter_index;
	}

	p_ir_info_sum->cal_normal_div_agc = (int)cal_d_normal_div_agc_div_shutter;
	p_ir_info_sum->cal_ir_div_agc = (int)cal_d_ir_div_agc_div_shutter/ 8 / 512 ;
}

static void cal_light_intensity(chan_aaa_stats_t* p_stat,
	mono_info_summary_t* p_mono_info_sum, u32 agc_step)
{
	int i = 0;
	u8 tile_row = p_stat->img_aaa_stats.normal_stats.tile_info.cfa_ae.ae_tile_num_row;
	u8 tile_col = p_stat->img_aaa_stats.normal_stats.tile_info.cfa_ae.ae_tile_num_col;
	double revert_agc_gain = cal_agc_gain(p_mono_info_sum->agc_index, agc_step);
	revert_agc_gain = (revert_agc_gain < 1) ? 1 : revert_agc_gain;
	double revert_shutter_gain = p_mono_info_sum->shutter_index;
	revert_shutter_gain = (revert_shutter_gain < 1) ? 1 : revert_shutter_gain;
	double revert_gain = revert_agc_gain * revert_shutter_gain;
	for(i = 0; i < tile_row * tile_col; i++){
		p_mono_info_sum->revert_lin_y[i] = (double)p_stat->img_aaa_stats.normal_stats.ae_info[i].lin_y * 64 / revert_gain;
	}
	p_mono_info_sum->tile_row = tile_row;
	p_mono_info_sum->tile_col = tile_col;
}

static int get_vin_cfg_info(int fd_iav, int chan_idx, u32* shutter_index, u32* agc_index)
{
	int rval = 0, vsrc_id = 0, vsrc_ctx = 0;
	struct iav_vin_idsp_config vin_idsp_cfg = {0};
	do{
		if(hal_get_vsrc_id(chan_idx, &vsrc_id) < 0){
			IFA_ERROR("hal_get_vsrc_id\n");
			rval = -1;
			break;
		}
		if(hal_get_vsrc_ctx(chan_idx, &vsrc_ctx) < 0){
			IFA_ERROR("hal_get_vsrc_ctx\n");
			rval = -1;
			break;
		}
		vin_idsp_cfg.idsp_cfg.chan_id = chan_idx;
		vin_idsp_cfg.vin_cfg.vsrc_id = vsrc_id;
		vin_idsp_cfg.vin_cfg.vsrc_ctx = vsrc_ctx;
		vin_idsp_cfg.vin_cfg.shutter_gp.vsrc_id = vsrc_id;
		vin_idsp_cfg.vin_cfg.shutter_gp.vsrc_ctx = vsrc_ctx;
		vin_idsp_cfg.vin_cfg.again_gp.vsrc_id = vsrc_id;
		vin_idsp_cfg.vin_cfg.again_gp.vsrc_ctx = vsrc_ctx;
		vin_idsp_cfg.vin_cfg.dgain_gp.vsrc_id = vsrc_id;
		vin_idsp_cfg.vin_cfg.dgain_gp.vsrc_ctx = vsrc_ctx;
		if(ioctl(fd_iav, IAV_IOC_GET_VIN_IDSP_CFG, &vin_idsp_cfg) < 0){
			perror("IAV_IOC_GET_VIN_IDSP_CFG");
			rval = -1;
			break;
		}
		*agc_index = vin_idsp_cfg.vin_cfg.again_gp.l;
		*shutter_index = vin_idsp_cfg.vin_cfg.shutter_gp.l;
	}while(0);

	return rval;
}
static void get_ir_info_summary(int fd_iav, int chan_index,
	chan_aaa_stats_t* p_chan_stats, ir_info_summary_t* p_ir_info_sum, u32 agc_step)
{
	get_vin_cfg_info(fd_iav, chan_index, &p_ir_info_sum->shutter_index, &p_ir_info_sum->agc_index);
	cal_ir_rgb_avg(p_chan_stats, p_ir_info_sum, agc_step);
}

static void get_sw_als_summary_rgb(int fd_iav, int chan_index,
	chan_aaa_stats_t* p_chan_stats, sw_als_summary_t* p_sw_als_sum)
{
	get_vin_cfg_info(fd_iav, chan_index, &p_sw_als_sum->shutter_index, &p_sw_als_sum->agc_index);
	cal_sw_als_avg_rgb(p_chan_stats, p_sw_als_sum);
}

static void get_mono_info_summary(int fd_iav, int chan_index,
	chan_aaa_stats_t* p_chan_stats, mono_info_summary_t* p_mono_info_sum, u32 agc_step)
{
	get_vin_cfg_info(fd_iav, chan_index, &p_mono_info_sum->shutter_index, &p_mono_info_sum->agc_index);
	cal_light_intensity(p_chan_stats, p_mono_info_sum, agc_step);
}

static int led_dev_ctrl(int chan_index, int op)
{
	int rval = 0;
	if(led_dev_op == NULL){
		IFA_INFO("Warning: No ir led ctrl function\n");
		rval = -1;
	}else{
		rval = led_dev_op(chan_index, op, g_ptr);
	}

	return rval;
}

static int get_day_and_night_next_status(ir_info_summary_t* p_ir_info_sum, ir_proc_config_t* p_irpoc_cfg,
	int *curr_status, int *pre_next_status, int chan_idx)
{
	curr_status = curr_status;
	int rval = 0;
	int img_ir_avg = p_ir_info_sum->ir_avg;
	int img_normal_avg = p_ir_info_sum->normal_avg;
	int cal_normal_div_agc = p_ir_info_sum->cal_normal_div_agc;

	int day_to_night_coefficient_sensitivity = (p_irpoc_cfg[chan_idx].rgbir_day_to_night_sensitivity == 0) ? 15
		:p_irpoc_cfg[chan_idx].rgbir_day_to_night_sensitivity;
	int night_to_day_coefficient_sensitivity = (p_irpoc_cfg[chan_idx].rgbir_night_to_day_sensitivity == 0) ? 15
		:p_irpoc_cfg[chan_idx].rgbir_night_to_day_sensitivity;

	int day_to_night_threshold = 0;
	int night_to_day_threshold = 0;
	if((curr_day_to_night_threshold[chan_idx] > 0) || (curr_night_to_day_threshold[chan_idx] > 0)){
		day_to_night_threshold = curr_day_to_night_threshold[chan_idx];
		night_to_day_threshold = curr_night_to_day_threshold[chan_idx];
	}else{
		day_to_night_threshold = p_irpoc_cfg[chan_idx].rgbir_day_to_night_threshold;
		night_to_day_threshold = p_irpoc_cfg[chan_idx].rgbir_night_to_day_threshold;
	}
	do{
		if((img_ir_avg < 0) || ((img_normal_avg + img_ir_avg) < 0)){
			IFA_ERROR("ir or normal statics are wrong\n");
			rval = -1;
			break;
		}
		IFA_DEBUG("cal_normal_div_agc=%d, [%d,%d]\n",cal_normal_div_agc, day_to_night_threshold,night_to_day_threshold);

		if(cal_normal_div_agc <= day_to_night_threshold){
			ir_status_integral_times[chan_idx] += 1;
			normal_div_agc_integral[chan_idx] += cal_normal_div_agc - day_to_night_threshold;
			if(ir_status_integral_times[chan_idx] >= day_to_night_coefficient_sensitivity){
				ir_status_integral_times[chan_idx] = 0;
				normal_div_agc_integral[chan_idx] = 0;
				pre_next_status[chan_idx] = IR_LED_CONTROL_TURN_ON;
				IFA_DEBUG("ir turn on[%d]: cal_normal_div_agc=%d\n", chan_idx, cal_normal_div_agc);
			}
		}
		if(cal_normal_div_agc >= night_to_day_threshold){
			ir_status_integral_times[chan_idx] += 1;
			normal_div_agc_integral[chan_idx] += cal_normal_div_agc - night_to_day_threshold;
			if(ir_status_integral_times[chan_idx] >= night_to_day_coefficient_sensitivity){
				ir_status_integral_times[chan_idx] = 0;
				normal_div_agc_integral[chan_idx] = 0;
				pre_next_status[chan_idx] = IR_LED_CONTROL_TURN_OFF;
				IFA_DEBUG("ir turn off[%d]: cal_normal_div_agc=%d\n", chan_idx, cal_normal_div_agc);
			}
		}
		if((normal_div_agc_integral[chan_idx] >= 0) && (cal_normal_div_agc < day_to_night_threshold)){
			ir_status_integral_times[chan_idx] = 0;
			normal_div_agc_integral[chan_idx] = 0;
		}else if(normal_div_agc_integral[chan_idx] <= 0 && (cal_normal_div_agc > night_to_day_threshold)){
			ir_status_integral_times[chan_idx] = 0;
			normal_div_agc_integral[chan_idx] = 0;
		}
	}while(0);

	return rval;
}

static int get_day_and_night_next_status_rgb(sw_als_summary_t* p_sw_als_sum, ir_proc_config_t* p_irpoc_cfg,
	int *curr_status, int *pre_next_status, int chan_idx)
{
	curr_status = curr_status;
	ir_proc_config_t* p_irpoc_chan_cfg = &p_irpoc_cfg[chan_idx];
	int normal_sw_als_r = p_sw_als_sum->normal_sw_als_r;
	int normal_sw_als_b = p_sw_als_sum->normal_sw_als_b;
	int day_to_night_threshold_r = p_irpoc_chan_cfg->rgb_day_to_night_threshold_r;
	int day_to_night_threshold_b = p_irpoc_chan_cfg->rgb_day_to_night_threshold_b;
	int night_to_day_threshold_r = p_irpoc_chan_cfg->rgb_night_to_day_threshold_r;
	int night_to_day_threshold_b = p_irpoc_chan_cfg->rgb_night_to_day_threshold_b;
	int day_to_night_switch_threshold = p_irpoc_chan_cfg->rgb_day_to_night_sensitivity;
	int night_to_day_switch_threshold = p_irpoc_chan_cfg->rgb_night_to_day_sensitivity;

	IFA_DEBUG("normal_sw_als_r = %d, [%d,%d]\n",normal_sw_als_r, day_to_night_threshold_r, night_to_day_threshold_r);
	IFA_DEBUG("normal_sw_als_b = %d, [%d,%d]\n",normal_sw_als_b, day_to_night_threshold_b, night_to_day_threshold_b);

	IFA_DEBUG("day_to_night count = %d, [%d]\n", day_to_night_intergral_times_rgb[chan_idx], day_to_night_switch_threshold);
	if(normal_sw_als_r<=day_to_night_threshold_r && normal_sw_als_b<=day_to_night_threshold_b){
		day_to_night_intergral_times_rgb[chan_idx]++;
		if(day_to_night_intergral_times_rgb[chan_idx] >= day_to_night_switch_threshold){
			day_to_night_intergral_times_rgb[chan_idx] = day_to_night_switch_threshold;
			pre_next_status[chan_idx] = IR_LED_CONTROL_TURN_ON;
			IFA_DEBUG("ir turn on[%d]: normal_sw_als_r = %d normal_sw_als_b = %d\n", chan_idx, normal_sw_als_r, normal_sw_als_b);
		}
	}else{
		day_to_night_intergral_times_rgb[chan_idx] = 0;
	}

	IFA_DEBUG("night_to_day count = %d, [%d]\n", night_to_day_intergral_times_rgb[chan_idx], night_to_day_switch_threshold);
	if(normal_sw_als_r>=night_to_day_threshold_r || normal_sw_als_b>=night_to_day_threshold_b){
		night_to_day_intergral_times_rgb[chan_idx]++;
		if(night_to_day_intergral_times_rgb[chan_idx] >= night_to_day_switch_threshold){
			night_to_day_intergral_times_rgb[chan_idx] = night_to_day_switch_threshold;
			pre_next_status[chan_idx] = IR_LED_CONTROL_TURN_OFF;
			IFA_DEBUG("ir turn off[%d]: normal_sw_als_r = %d normal_sw_als_b = %d\n", chan_idx, normal_sw_als_r, normal_sw_als_b);
		}
	}else{
		night_to_day_intergral_times_rgb[chan_idx] = 0;
	}

	return 0;
}

static int ir_switch_post_process(ir_proc_config_t* p_irpoc_cfg, int *pre_next_status,
	int *next_status, int *p_sensor_status, int chan_num)
{
	int rval = 0;
	int chan_id = 0;
	int next_sync_status = IR_LED_CONTROL_TURN_OFF;
	int tmp_status[IMG_MAX_VIN_CHANNEL_NUM];

	for(chan_id = 0; chan_id < chan_num; chan_id++){
		tmp_status[chan_id] = IR_LED_CONTROL_TURN_OFF;
		if(p_irpoc_cfg[chan_id].ir_switch_master_channel_id == 0xffff){//auto sync
			if(p_sensor_status[chan_id] == 0){
				if(pre_next_status[chan_id] == IR_LED_CONTROL_TURN_ON){
					next_sync_status = IR_LED_CONTROL_TURN_ON;
				}
			}
		}
	}
	//do post-process
	for(chan_id = 0; chan_id < chan_num; chan_id++){
		if(p_irpoc_cfg[chan_id].ir_proc_day_night_switch_enable){
			if(p_irpoc_cfg[chan_id].ir_switch_master_channel_id == 0xffff){//auto sync
				tmp_status[chan_id] = next_sync_status;
			}else{//master sync
				tmp_status[chan_id] = pre_next_status[p_irpoc_cfg[chan_id].ir_switch_master_channel_id];
			}
		}
	}
	for(chan_id = 0; chan_id < chan_num; chan_id++){
		next_status[chan_id] = tmp_status[chan_id];
		//manual mode
		if(manual_set_status[chan_id] == IR_LED_CONTROL_TURN_ON){
			next_status[chan_id] = IR_LED_CONTROL_TURN_ON;
		}else if(manual_set_status[chan_id] == IR_LED_CONTROL_TURN_OFF){
			next_status[chan_id] = IR_LED_CONTROL_TURN_OFF;
		}
	}

	return rval;
}

static int do_ir_switch_control(ir_proc_config_t* p_irpoc_cfg, int *curr_status, int *next_status, int chan_num)
{
	int rval = 0;
	int chan_id = 0;
	int bw_mode[IMG_MAX_VIN_CHANNEL_NUM] = {0};
	u8 switch_control_flag[IMG_MAX_VIN_CHANNEL_NUM] = {0};

	for(chan_id = 0; chan_id < chan_num; chan_id++){
		if(p_irpoc_cfg[chan_id].ir_proc_day_night_switch_enable){
			//update 3A
			if(curr_status[chan_id] != next_status[chan_id]){
				if(next_status[chan_id] == IR_LED_CONTROL_TURN_ON){
					bw_mode[chan_id] = 1;
				}else if(next_status[chan_id] == IR_LED_CONTROL_TURN_OFF){
					bw_mode[chan_id] = 0;
				}
				if(img_set_bw_mode(bw_mode, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
					IFA_INFO("Warning: img_set_bw_mode[chan-%d] failed!\n", chan_id);
					switch_control_flag[chan_id] = 0;
				}else{
					switch_control_flag[chan_id] = 1;
				}
				// update ir led
				if(switch_control_flag[chan_id] > 0){//success
					if(p_irpoc_cfg[chan_id].ir_led_ctrl_enable == 1){
						if(led_dev_ctrl(chan_id, next_status[chan_id]) < 0){//failed
							IFA_INFO("Warning: Led control(%d)[chan-%d] failed!\n", next_status[chan_id], chan_id);
							switch_control_flag[chan_id] = 0;
							//resume
							bw_mode[chan_id] = !bw_mode[chan_id];
							if(img_set_bw_mode(bw_mode, UPDATE_VIN_CHAN_INDEX(chan_id)) < 0){
								IFA_INFO("Warning: resume[chan-%d] failed!\n", chan_id);
							}
						}
					}
					if(switch_control_flag[chan_id] > 0){
						curr_status[chan_id] = next_status[chan_id];//update
						IFA_INFO("IR %s\n", curr_status[chan_id]==IR_LED_CONTROL_TURN_ON? "turn on":"turn off");
					}
				}
			}
		}
	}

	return rval;
}

static int shield_warning(int chan_idx, mono_info_summary_t* p_mono_info_sum, ir_proc_config_t* p_irpoc_cfg)
{
	chan_idx = chan_idx;
	u8 tile_row = p_mono_info_sum->tile_row;
	u8 tile_col = p_mono_info_sum->tile_col;
	int i = 0;
	u32 light_intensity_base = p_irpoc_cfg->light_intensity_base;
	u32 light_intensity_strength = p_irpoc_cfg->light_intensity_strength;
	u32 above_light_base_count = 0;
	//printf("\nrevert tile\n");
	for(i = 0; i< tile_row*tile_col; i++){
		if(i%12==0){
			//printf("\n");
		}
		//printf("%d	", p_mono_info_sum->revert_lin_y[i]);
		if(p_mono_info_sum->revert_lin_y[i] > light_intensity_base){
			above_light_base_count++;
		}
	}
	IFA_DEBUG("shield_warning, above_light_base_count = %d\n",above_light_base_count);
	if(above_light_base_count > light_intensity_strength)
	{
		IFA_INFO("WARNING: PLEASE CHECK WHETHER LENS WAS SHIELDED.\n");
	}
	return 0;
}

static int img_flow_get_chip_stats(int fd_iav, struct vindev_chip_status* p_chip_status)
{
	if(p_chip_status == NULL)
		return -1;
	if(ioctl(fd_iav, IAV_IOC_VIN_GET_CHIP_STATUS, p_chip_status)<0) {
		printf("IAV_IOC_VIN_GET_CHIP_STATUS");
		return -1;
	}
	return 0;
}

int create_ir_led_ctrl_loop(img_gen_info_t *p_img_flow_info, ir_proc_config_t *p_irpoc_cfg)
{
	return 0;
	int chan_id = 0, chan_num = 0, rval = 0, fd_iav = -1;
	ir_info_summary_t ir_info_summary = {0};
	sw_als_summary_t sw_als_summary = {0};
	mono_info_summary_t mono_info_summary = {0};
	img_config_info_t img_cfg[IMG_MAX_VIN_CHANNEL_NUM] = {0};
	u32 agc_steps[IMG_MAX_VIN_CHANNEL_NUM] = {0};
	u32 line_time[IMG_MAX_VIN_CHANNEL_NUM] = {0};
	int curr_status[IMG_MAX_VIN_CHANNEL_NUM];
	int pre_next_status[IMG_MAX_VIN_CHANNEL_NUM];
	int next_status[IMG_MAX_VIN_CHANNEL_NUM];
	struct vindev_chip_status chip_status;
	int sensor_status[IMG_MAX_VIN_CHANNEL_NUM] = {0};

	do{
		if(p_img_flow_info == NULL || p_irpoc_cfg == NULL){
			IFA_ERROR("the input of create_ir_led_ctrl_loop has NULL pointer\n");
			rval = -1;
			break;
		}
		fd_iav = p_img_flow_info->fd_iav;
		chan_num = p_img_flow_info->chan_num;
		for(chan_id = 0; chan_id < chan_num; chan_id++){
			curr_status[chan_id] = IR_LED_CONTROL_TURN_OFF;
			pre_next_status[chan_id] = IR_LED_CONTROL_TURN_OFF;
			next_status[chan_id] = IR_LED_CONTROL_TURN_OFF;
			img_cfg[chan_id] = p_img_flow_info->flow_chan_pkg[chan_id].img_cfg;
			agc_steps[chan_id] = p_img_flow_info->flow_chan_pkg[chan_id].vin_aaa_info.agc_step;
			line_time[chan_id] = p_img_flow_info->flow_chan_pkg[chan_id].vin_aaa_info.line_time;
			day_to_night_intergral_times_rgb[chan_id] = 0;
			night_to_day_intergral_times_rgb[chan_id] = 0;
			if(p_irpoc_cfg[chan_id].ir_led_ctrl_enable){
				if(led_dev_ctrl(chan_id, IR_LED_CONTROL_TURN_OFF) < 0){
					IFA_INFO("Warning: Led control(%d)[chan-%d] failed!\n", IR_LED_CONTROL_TURN_OFF, chan_id);
				}
			}
			IFA_INFO("master_channel_id = %d\n",p_irpoc_cfg[chan_id].ir_switch_master_channel_id);
		}
		prepare_to_get_statistics(&g_aaa_stats_data, &img_aaa_stats_data);

		while(!exit_ir_proc_loop_flag){
			if(img_get_lastest_aaa_stats(fd_iav, &g_aaa_stats_data) < 0){
				IFA_ERROR("img_get_lastest_aaa_stats\n");
				continue;
			}
			if(parse_aaa_data(&g_aaa_stats_data, img_cfg, &mv_chan_aaa_stats)<0){
				IFA_ERROR("parse_aaa_data\n");
				continue;
			}
			for(chan_id = 0; chan_id < chan_num; chan_id++){
				if(mv_chan_aaa_stats.stats_update_flag[chan_id]){
					chip_status.vsrc_id = p_img_flow_info->flow_chan_pkg[chan_id].vin_aaa_info.vsrc_id;
					if(img_flow_get_chip_stats(fd_iav, &chip_status) < 0){
						IFA_ERROR("img_flow_get_chip_stats\n");
						continue;
					}
					sensor_status[chan_id] = chip_status.access_status;
					IFA_DEBUG("chip_status[%d] = %d\n", chan_id, chip_status.access_status);
					if(p_irpoc_cfg[chan_id].ir_proc_day_night_switch_enable){
						if(p_irpoc_cfg[chan_id].ir_proc_als_mode == IR_ALS_MODE_RGBIR){
							get_ir_info_summary(fd_iav, chan_id, &mv_chan_aaa_stats.chan_aaa_stats[chan_id],
							&ir_info_summary, agc_steps[chan_id]);
							get_day_and_night_next_status(&ir_info_summary, p_irpoc_cfg, curr_status, pre_next_status, chan_id);
						}else if(p_irpoc_cfg[chan_id].ir_proc_als_mode == IR_ALS_MODE_RGB){
							sw_als_summary.line_time = line_time[chan_id];
							sw_als_summary.agc_step = agc_steps[chan_id];
							sw_als_summary.normal_unit_r = p_irpoc_cfg[chan_id].rgb_normalize_unit_r;
							sw_als_summary.normal_unit_b = p_irpoc_cfg[chan_id].rgb_normalize_unit_b;
							sw_als_summary.vis_ratio = p_irpoc_cfg[chan_id].rgb_vis_ratio;
							sw_als_summary.ir_mul_ratio = p_irpoc_cfg[chan_id].rgb_ir_mul_ratio;
							get_sw_als_summary_rgb(fd_iav, chan_id, &mv_chan_aaa_stats.chan_aaa_stats[chan_id], &sw_als_summary);
							get_day_and_night_next_status_rgb(&sw_als_summary, p_irpoc_cfg, curr_status, pre_next_status, chan_id);
						}else{
							IFA_ERROR("Invalid ir_proc_als_mode.\n");
							continue;
						}
					}
					if(p_irpoc_cfg[chan_id].ir_proc_shield_warning_enable){
						get_mono_info_summary(fd_iav, chan_id, &mv_chan_aaa_stats.chan_aaa_stats[chan_id],
							&mono_info_summary, agc_steps[chan_id]);
						shield_warning(chan_id, &mono_info_summary, p_irpoc_cfg);
					}
				}
			}
			ir_switch_post_process(p_irpoc_cfg, pre_next_status, next_status, sensor_status, chan_num);
			do_ir_switch_control(p_irpoc_cfg, curr_status, next_status, chan_num);
			wait_irq_count(1);
		}
	}while(0);

	return rval;
}

int destroy_ir_led_ctrl_loop()
{
	exit_ir_proc_loop_flag =1;
	//reset led dev to be added
	return 0;
}
