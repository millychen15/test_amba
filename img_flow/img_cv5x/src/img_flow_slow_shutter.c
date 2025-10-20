/*
 * img_flow_slow_shutter.c
 *
 * History:
 *    Author: jhchen <jhchen@ambarella.com>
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

#include "basetypes.h"
#include "iav_common.h"
#include "iav_ioctl.h"
#include "img_struct_arch.h"
#include "img_api_arch.h"
#include "img_flow_func.h"

typedef enum {
	ADD_SHUTTER = 0,
	ADD_AGC = 1,
	ADD_SHUTTER_AGC = 2,
} ADD_TYPE;

typedef enum {
	CHANGE_SHUTTER = 0,
	CHANGE_AGC = 1,
	CHANGE_IRIS = 2,
} CHANGE_TYPE;


#define	WAIT_LENGTH		(3)
u8 exit_slow_shu_proc_loop_flag=0;
extern img_gen_info_t amba_img_flow_info;

static int add_head_ae_line(u8 add_type, ae_line_info_t *p_ae_line_info, u32 sht_min, u32 agc_min)
{
	int rval = 0;

	do{
		if(p_ae_line_info == NULL){
			IFA_ERROR("the input of add_head_ae_line is NULL pointer\n");
			rval = -1;
			break;
		}
		u8 change_type = 0;
		u32 *line_num = &p_ae_line_info[0].line_num;
		u32 *line_belt = &p_ae_line_info[0].line_belt;
		line_t tmp_lines[MAX_AE_LINES_NUM] = {0};

		if(p_ae_line_info[0].lines[0].start.factor[0] != p_ae_line_info[0].lines[0].end.factor[0]){
			change_type = CHANGE_SHUTTER;
		}else if(p_ae_line_info[0].lines[0].start.factor[1] != p_ae_line_info[0].lines[0].end.factor[1]){
			change_type = CHANGE_AGC;
		}else{
			change_type = CHANGE_IRIS;
		}
		*line_num += 1;
		*line_belt += 1;

		memcpy(tmp_lines,&p_ae_line_info[0].lines[0],sizeof(line_t)*(*line_num-1));
		memcpy(&p_ae_line_info[0].lines[1],tmp_lines,sizeof(line_t)*(*line_num-1));

		switch (change_type){
			case CHANGE_SHUTTER:
				if(add_type == ADD_SHUTTER){
					p_ae_line_info[0].lines[0].start.factor[0] = sht_min;
					p_ae_line_info[0].lines[0].end.factor[0] = p_ae_line_info[0].lines[1].start.factor[0];
				}else if(add_type == ADD_AGC){
					p_ae_line_info[0].lines[0].start.factor[1] = agc_min;
					p_ae_line_info[0].lines[0].end.factor[1] = agc_min;
				}else{
					p_ae_line_info[0].lines[0].start.factor[0] = sht_min;
					p_ae_line_info[0].lines[0].start.factor[1] = agc_min;
					p_ae_line_info[0].lines[0].end.factor[1] = agc_min;
				}
				break;
			case CHANGE_AGC:
				if(add_type == ADD_SHUTTER){
					p_ae_line_info[0].lines[0].start.factor[0] = sht_min;
					p_ae_line_info[0].lines[0].end.factor[0] = sht_min;
				}else if(add_type == ADD_AGC){
					p_ae_line_info[0].lines[0].start.factor[1] = agc_min;
					p_ae_line_info[0].lines[0].end.factor[1] = p_ae_line_info[0].lines[1].start.factor[1];
				}else{
					p_ae_line_info[0].lines[0].start.factor[0] = sht_min;
					p_ae_line_info[0].lines[0].start.factor[1] = sht_min;
					p_ae_line_info[0].lines[0].end.factor[0] = agc_min;
				}
				break;
			case CHANGE_IRIS:
			default:
				break;
		}
	}while(0);

	return rval;
}

static int add_tail_ae_line(u8 add_type, ae_line_info_t *p_ae_line_info, u32 sht_max, u32 agc_max, u32 default_fps)
{
	int rval = 0;

	do{
		if(p_ae_line_info == NULL){
			IFA_ERROR("the input of add_tail_ae_line is NULL pointer\n");
			rval = -1;
			break;
		}
		u8 change_type = 0;
		u32 *line_num = &p_ae_line_info[0].line_num;
		u32 *line_belt = &p_ae_line_info[0].line_belt;

		if(p_ae_line_info[0].lines[*line_num-1].start.factor[0] != p_ae_line_info[0].lines[*line_num-1].end.factor[0]){
			change_type = CHANGE_SHUTTER;
		}else if(p_ae_line_info[0].lines[*line_num-1].start.factor[1] != p_ae_line_info[0].lines[*line_num-1].end.factor[1]){
			change_type = CHANGE_AGC;
		}else{
			change_type = CHANGE_IRIS;
		}
		*line_num += 1;
		memcpy(&p_ae_line_info[0].lines[*line_num-1],&p_ae_line_info[0].lines[*line_num-2],sizeof(line_t));

		switch (change_type){
			case CHANGE_SHUTTER:
				if(add_type == ADD_SHUTTER){
					p_ae_line_info[0].lines[*line_num-1].start.factor[0] = p_ae_line_info[0].lines[*line_num-2].end.factor[0];
					p_ae_line_info[0].lines[*line_num-1].end.factor[0] = sht_max;
				}else if(add_type == ADD_AGC){
					p_ae_line_info[0].lines[*line_num-1].start.factor[1] = agc_max;
					p_ae_line_info[0].lines[*line_num-1].end.factor[1] = agc_max;
				}else{
					p_ae_line_info[0].lines[*line_num-1].start.factor[0] = agc_max;
					p_ae_line_info[0].lines[*line_num-1].end.factor[0] = sht_max;
					p_ae_line_info[0].lines[*line_num-1].end.factor[1] = agc_max;
				}
				break;
			case CHANGE_AGC:
				if(add_type == ADD_SHUTTER){
					p_ae_line_info[0].lines[*line_num-1].start.factor[0] = sht_max;
					p_ae_line_info[0].lines[*line_num-1].end.factor[0] = sht_max;
				}else if(add_type == ADD_AGC){
					p_ae_line_info[0].lines[*line_num-1].start.factor[1] = p_ae_line_info[0].lines[*line_num-2].end.factor[1];
					p_ae_line_info[0].lines[*line_num-1].end.factor[1] = agc_max;
				}else{
					p_ae_line_info[0].lines[*line_num-1].start.factor[0] = sht_max;
					p_ae_line_info[0].lines[*line_num-1].end.factor[0] = sht_max;
					p_ae_line_info[0].lines[*line_num-1].end.factor[1] = agc_max;
				}
				break;
			case CHANGE_IRIS:
			default:
				break;
		}
		if(p_ae_line_info[0].lines[*line_num-1].end.factor[0] < (int)default_fps){
			*line_belt += 1;
		}
	}while(0);

	return rval;
}

static int set_ae_line_limits(img_gen_ae_line_param* p_ae_line_param)
{
	int rval = 0;
	do{
		if(p_ae_line_param == NULL){
			IFA_ERROR("the input of img_flow_set_ae_line_limits is NULL pointer\n");
			rval = -1;
			break;
		}
		ae_line_info_t *ae_line_info = p_ae_line_param->ae_lines.ae_line_info;
		u32 line_num = ae_line_info[0].line_num;//only setting long frame

		int sht_min = p_ae_line_param->shutter_time_min;
		int sht_max = p_ae_line_param->shutter_time_max;
		int agc_min = p_ae_line_param->sensor_gain_min;
		int agc_max = p_ae_line_param->sensor_gain_max;

		if(agc_max > (int)p_ae_line_param->allowable_gain_max){
			IFA_ERROR("the agc_max[%d] is larger than allowable_gain_max[%d]\n",agc_max,
				p_ae_line_param->allowable_gain_max);
			rval = -1;
			break;
		}

		int sht_min_line = ae_line_info[0].lines[0].start.factor[0];
		int sht_max_line = ae_line_info[0].lines[line_num-1].end.factor[0];
		int agc_min_line = ae_line_info[0].lines[0].start.factor[1];
		int agc_max_line = ae_line_info[0].lines[line_num-1].end.factor[1];

		if(sht_max < sht_min){
			IFA_ERROR("the shutter limit max[%d] is smaller than min[%d]\n", sht_max, sht_min);
			rval = -1;
			break;
		}
		if(agc_max < agc_min){
			IFA_ERROR("the agc limit max[%d] is smaller than min[%d]\n", agc_max, agc_min);
			rval = -1;
			break;
		}

		if(sht_max>sht_max_line && agc_max>agc_max_line){
			if(add_tail_ae_line(ADD_SHUTTER_AGC, ae_line_info, sht_max, agc_max, p_ae_line_param->default_vin_fps)<0){
				IFA_ERROR("add_tail_ae_line: ADD_SHUTTER_AGC \n");
				rval = -1;
				break;
			}
		}else{
			if(sht_max>sht_max_line){
				if(add_tail_ae_line(ADD_SHUTTER, ae_line_info, sht_max, agc_max, p_ae_line_param->default_vin_fps)<0){
					IFA_ERROR("add_tail_ae_line: ADD_SHUTTER\n");
					rval = -1;
					break;
				}
			}
			if(agc_max>agc_max_line){
				if(add_tail_ae_line(ADD_AGC, ae_line_info, sht_max, agc_max, p_ae_line_param->default_vin_fps)<0){
					IFA_ERROR("add_tail_ae_line: ADD_AGC\n");
					rval = -1;
					break;
				}
			}
		}

		if(sht_min<sht_min_line && agc_min<agc_min_line){
			if(add_head_ae_line(ADD_SHUTTER_AGC, ae_line_info, sht_min, agc_min)<0){
				IFA_ERROR("add_head_ae_line: ADD_SHUTTER_AGC\n");
				rval = -1;
				break;
			}
		}else{
			if(sht_min<sht_min_line){
				if(add_head_ae_line(ADD_SHUTTER, ae_line_info, sht_min, agc_min)<0){
					IFA_ERROR("add_head_ae_line: ADD_SHUTTER\n");
					rval = -1;
					break;
				}
			}
			if(agc_min<agc_min_line){
				if(add_head_ae_line(ADD_AGC, ae_line_info, sht_min, agc_min)<0){
					IFA_ERROR("add_head_ae_line: ADD_AGC\n");
					rval = -1;
					break;
				}
			}
		}
		line_num = ae_line_info[0].line_num;//only setting long frame

		for(u32 i=0;i<line_num;i++){
			ae_line_info[0].lines[i].start.factor[0] = IMG_FLOW_CHECK_LIMIT(
				ae_line_info[0].lines[i].start.factor[0],sht_min,sht_max);
			ae_line_info[0].lines[i].end.factor[0] = IMG_FLOW_CHECK_LIMIT(
				ae_line_info[0].lines[i].end.factor[0],sht_min,sht_max);

			ae_line_info[0].lines[i].start.factor[1] = IMG_FLOW_CHECK_LIMIT(
				ae_line_info[0].lines[i].start.factor[1],agc_min,agc_max);
			ae_line_info[0].lines[i].end.factor[1] = IMG_FLOW_CHECK_LIMIT(
				ae_line_info[0].lines[i].end.factor[1],agc_min,agc_max);
		}
	}while(0);

	return rval;
}

static inline int get_vin_framerate(int fd_iav, struct vindev_fps *vsrc_fps)
{
	if (ioctl(fd_iav, IAV_IOC_VIN_GET_FPS, vsrc_fps) < 0) {
		perror("IAV_IOC_VIN_GET_FPS");
		return -1;
	}

	return 0;
}

int set_vin_framerate(int fd_iav, struct vindev_fps *vsrc_fps)
{
	wait_irq_count(1);
	if (ioctl(fd_iav, IAV_IOC_VIN_SET_FPS, vsrc_fps) < 0) {
		perror("IAV_IOC_VIN_SET_FPS");
		return -1;
	}

	return 0;
}

int ae_line_check(ae_lines_config_t* p_ae_line_config)
{
	int rval = 0;

	do{
		if(p_ae_line_config == NULL){
			IFA_ERROR("the input of img_flow_ae_line_check is NULL pointer\n");
			rval = -1;
			break;
		}
		u32 line_num = p_ae_line_config->ae_line_info[0].line_num;//long frame
		u32 line_belt = p_ae_line_config->ae_line_info[0].line_belt;
		line_t *lines = p_ae_line_config->ae_line_info[0].lines;
		if(line_num<1){
			IFA_ERROR("This ae line num is smaller than 1\n");
			rval = -1;
			break;
		}
		if(line_belt<1){
			IFA_ERROR("This ae line belt is smaller than 1\n");
			rval = -1;
			break;
		}
		for(u32 i=0;i<line_num;i++){
			if((lines[i].start.factor[0] > lines[i].end.factor[0])
				||(lines[i].start.factor[1] > lines[i].end.factor[1])
				||(lines[i].start.factor[2] > lines[i].end.factor[2])
				||((lines[i].start.factor[0]!=lines[i].end.factor[0])
				&& (lines[i].start.factor[1]!=lines[i].end.factor[1]))
				){
				IFA_ERROR("This ae line is setting error[line_%d][%d %d %d -> %d %d %d]\n",i,
					lines[i].start.factor[0],lines[i].start.factor[1],lines[i].start.factor[2],
					lines[i].end.factor[0],lines[i].end.factor[1],lines[i].end.factor[2]);
				rval = -1;
				break;
			}
		}

	}while(0);

	return rval;
}

int set_ae_line(img_gen_ae_line_param* p_ae_line_param, int chan_id)//only for long frame
{
	int rval = 0;

	do{
		if(p_ae_line_param == NULL){
			IFA_ERROR("the input of img_flow_set_ae_line is NULL pointer\n");
			rval = -1;
			break;
		}
		if(set_ae_line_limits(p_ae_line_param)<0){
			IFA_ERROR("set_ae_line_limits\n");
			rval = -1;
			break;
		}

		int agc_step = amba_img_flow_info.flow_chan_pkg[chan_id].vin_aaa_info.agc_step;
		u32 line_num = p_ae_line_param->ae_lines.ae_line_info[0].line_num;
		u32 line_belt = p_ae_line_param->ae_lines.ae_line_info[0].line_belt;

		ae_lines_config_t ae_line_cfg[CONFIG_AMBARELLA_MAX_CHANNEL_NUM] = {0};
		line_t ae_lines[MAX_AE_LINES_NUM] = {0};
		ae_line_info_t *ae_line_info = &ae_line_cfg[chan_id].ae_line_info[0];//long frame

		ae_line_info->line_belt = line_belt;
		ae_line_info->line_num = line_num;
		if(ae_line_check(&p_ae_line_param->ae_lines)<0){
			IFA_ERROR("ae_line_check failure\n");
			rval = -1;
			break;
		}
		memcpy(ae_lines, p_ae_line_param->ae_lines.ae_line_info[0].lines, MAX_AE_LINES_NUM * sizeof(line_t));
		if (img_format_ae_line(amba_img_flow_info.fd_iav, ae_lines, line_num, agc_step, chan_id) < 0) {
			IFA_ERROR("img_format_ae_line : line_num [%d].\n",line_num);
			return -1;
		}
		memcpy(ae_line_info->lines,ae_lines, line_num * sizeof(line_t));
		if(amba_img_flow_info.flow_chan_pkg[chan_id].img_cfg.is_actived_chan){
			if(img_set_ae_exp_lines(ae_line_cfg, 1<<chan_id) < 0){
				IFA_ERROR("img_set_ae_exp_lines\n");
				rval = -1;
				break;
			}
		}else{
			IFA_INFO("!!!vin[%d] is broken, can not set ae lines!\n", chan_id);
		}
	}while(0);

	return rval;
}

int create_slow_sht_ctrl_loop(img_gen_info_t* p_img_flow_info, img_gen_ae_line_param *p_ae_param)
{
	int rval = 0;
	u16 belt[CONFIG_AMBARELLA_MAX_CHANNEL_NUM] = {0};
	u8 cursors[CONFIG_AMBARELLA_MAX_CHANNEL_NUM] = {0};
	img_gen_ae_line_param current_ae_line_param;
	int transition_counter = 0;
	img_gen_ae_line_param *ae_params = NULL;
	img_config_info_t *img_config = NULL;
	u32 line_num =0;
	u32 belt_def = 0;			//default belt
	u32 belt_cur;				//current belt
	line_t *ae_lines = NULL;	//ae lines
	line_t *line = NULL;		//last line
	u8 ae_cursor = 0;			//current cursor

	struct vindev_fps fps_mv;
	u32 curr_frame_time = 0, default_frame_time = 0, target_frame_time = 0;

	do{
		if((p_img_flow_info == NULL) || (p_ae_param == NULL)){
			IFA_ERROR("the input of create_slow_sht_ctrl_loop is NULL pointer\n");
			rval = -1;
			break;
		}
		for (u8 id = 0; CHECK_CHAN_ID(id, p_img_flow_info->chan_num); id++) {
			belt[id] = p_ae_param[id].ae_lines.ae_line_info[0].line_belt;
		}
		while(!exit_slow_shu_proc_loop_flag){
			wait_irq_count(1);
			img_get_ae_cursor(cursors);

			for (u8 id = 0; CHECK_CHAN_ID(id, p_img_flow_info->chan_num); id++) {
				if(get_current_ae_line_param(&current_ae_line_param,id)<0){
					IFA_ERROR("get_current_ae_line_param\n");
					rval = -1;
					break;
				}
				ae_params = &p_ae_param[id];
				img_config = &p_img_flow_info->flow_chan_pkg[id].img_cfg;
				belt_def = ae_params->ae_lines.ae_line_info[0].line_belt;
				line_num = ae_params->ae_lines.ae_line_info[0].line_num;
				ae_lines = ae_params->ae_lines.ae_line_info[0].lines;
				ae_cursor = cursors[id];
				default_frame_time = ae_params->default_vin_fps;

				if (!img_config->sensor_ctrl) {//can't control sensor
					continue;
				}
				fps_mv.vsrc_id = img_config->vsrc_id;

				if (current_ae_line_param.slow_shutter_enable) {//enable slow shutter
			 		if (get_vin_framerate(p_img_flow_info->fd_iav, &fps_mv) < 0) {
						IFA_ERROR("get_vin_framerate\n");
				 		rval = -1;
						break;
			 		}
					curr_frame_time = fps_mv.fps;
					belt_cur = IMG_FLOW_MAX(ae_cursor, belt_def);
					belt_cur = IMG_FLOW_MIN(belt_cur, line_num);

			 		line = &ae_lines[belt_cur - 1];
					target_frame_time = line->end.factor[0];
					if (target_frame_time < default_frame_time) {
						target_frame_time = default_frame_time;
					}

					if (target_frame_time != curr_frame_time) {
						IFA_DEBUG("[FPS][%d]belt_cur=%d,belt_def=%d,ae_cursor=%d,line_num=%d\n",id,belt_cur,belt_def,ae_cursor,line_num);
						++transition_counter;
						if (transition_counter == WAIT_LENGTH) {
							fps_mv.fps = target_frame_time;
							if(set_vin_framerate(p_img_flow_info->fd_iav,&fps_mv)<0){
								IFA_ERROR("set_vin_framerate\n");
						 		rval = -1;
								break;
							}
							belt[id] = belt_cur;
							if(img_set_ae_loosen_belt(belt, 1 << id)<0){
								IFA_ERROR("img_set_ae_loosen_belt\n");
						 		rval = -1;
								break;
							}
							ae_params->current_vin_fps= fps_mv.fps;
							IFA_INFO("[CHANGE FPS][%d]= fps_def[%d], fps_curr[%d], fps_target[%d], belt_curr[%d].\n",id,
								default_frame_time, curr_frame_time,target_frame_time, belt_cur);
							transition_counter = 0;
						}
					} else {
						IFA_DEBUG("[Belt][%d]belt_cur=%d,belt_def=%d,ae_cursor=%d,line_num=%d\n",id,belt_cur,belt_def,ae_cursor,line_num);
						if ((belt_cur > belt_def) && (ae_cursor <= line_num)) {
							++transition_counter;
							if (transition_counter == WAIT_LENGTH) {
								belt[id] = belt_cur;
								if(img_set_ae_loosen_belt(belt, 1 << id)<0){
									IFA_ERROR("img_set_ae_loosen_belt\n");
							 		rval = -1;
									break;
								}
								IFA_INFO("[CHANGE Belt][%d]= belt_def[%d], belt_curr[%d], ae_cursor[%d].\n",id,belt_def,belt_cur,ae_cursor);
								transition_counter = 0;
							}
						}
					}
				} else {//disable slow shutter
					if (ae_params->current_vin_fps > default_frame_time) {
						fps_mv.fps = ae_params->default_vin_fps;
						if (set_vin_framerate(p_img_flow_info->fd_iav,&fps_mv) < 0) {
							IFA_ERROR("set_vin_framerate\n");
							rval = -1;
						} else {
							ae_params->current_vin_fps = default_frame_time;
						}
						belt[id] = ae_params->ae_lines.ae_line_info[0].line_belt;
						if(img_set_ae_loosen_belt(belt, 1<<id)<0){
							IFA_ERROR("img_set_ae_loosen_belt\n");
					 		rval = -1;
							break;
						}
					}
				}
			}
			if(rval<0){
				break;
			}
		}
	}while(0);

	return rval;
}

int destroy_slow_sht_ctrl_loop()
{
	exit_slow_shu_proc_loop_flag = 1;
	return 0;
}
