/*
 * tml_proc.c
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
#include <sys/mman.h>

#include <fcntl.h>
#include <unistd.h>
#include <math.h>

#include "basetypes.h"
#include "ambas_imgproc_arch.h"
#include "ambas_imgproc_ioctl_arch.h"
#include "img_struct_arch.h"
#include "img_api_arch.h"
#include "iav_ioctl.h"

#include<pthread.h>

#define MOTOR_N1		5//fix me
#define MOTOR_P1		6

extern void wait_irq_count(int num);
u8 exit_tml_proc_loop_flag=0;

#if 0
static uintptr dsp_user_start=0;
static int dsp_user_size=0;
static void tml_wait_irq_count(int fd_iav,int chan_num,int irq_num)
{
	u16 channel_map = (1 << chan_num) - 1;

	do {
		ioctl(fd_iav, IAV_IOC_WAIT_NEXT_IDSP_FRAME, channel_map);
	} while (--irq_num > 0&&(exit_tml_proc_loop_flag ==0));
}

int dsp_buffer_mapping(int fd_iav)
{
	struct iav_querymem  querybuf = {0};
	//map iav dsp partition
	querybuf.mid = IAV_MEM_PARTITION;
	querybuf.arg.partition.pid =IAV_PART_DSP;
	if (ioctl(fd_iav, IAV_IOC_QUERY_MEMBLOCK, &querybuf) < 0) {
		perror("IAV_IOC_MAP_IMGPROC");
		return -1;
	}
	u32 dsp_phys_start = querybuf.arg.partition.mem.addr;
	dsp_user_start = (uintptr)mmap(NULL, querybuf.arg.partition.mem.length, PROT_READ|PROT_WRITE, MAP_SHARED, fd_iav, dsp_phys_start);
	if (dsp_user_start == (uintptr)MAP_FAILED) {
		perror("mmap failed\n");
		return -1;
	}
	dsp_user_size =querybuf.arg.partition.mem.length;
	return 0;
}
int prepare_for_tml_calib(int fd_iav,tml_calib_info_t* calib_memory_p,tml_proc_config_t* p_tml_proc_cfg, int chan_index)
{
	if(dsp_buffer_mapping(fd_iav)<0){
		return -1;
	}
	struct iav_querydesc query_desc;
	struct iav_tmlbufdesc *thm_desc;
	int rval = 0;
	int calib_raw_size;
	int i;

	calib_memory_p->active_calib_frame_num=p_tml_proc_cfg->raw_num;
	memset(&query_desc, 0, sizeof(query_desc));
	query_desc.qid = IAV_DESC_TML;
	thm_desc = &query_desc.arg.tml;
	thm_desc->chan_id = chan_index;
	if (ioctl(fd_iav, IAV_IOC_QUERY_DESC, &query_desc) < 0) {
		perror("IAV_IOC_QUERY_DESC");
		return rval = -1;
	}
	calib_memory_p->calib_raw_width = thm_desc->packed_raw_width;
	calib_memory_p->calib_raw_height = thm_desc->packed_raw_height;
	calib_memory_p->calib_raw_pitch = thm_desc->packed_raw_pitch;
	calib_raw_size = calib_memory_p->calib_raw_pitch * calib_memory_p->calib_raw_height;
	for(i = 0; i < MAX_CALIB_FRAME; i++) {
		if((calib_memory_p->calib_raw_in[i] = calloc(calib_raw_size, 1))<0) {
			perror("calloc failed\n");
			return -1;
		}
	}
	uintptr_t tml_map_buf;
	u32 buf_size =0;
	img_get_tml_map_buf(&tml_map_buf, &buf_size, chan_index);

	calib_memory_p->calib_raw_out=(void*)tml_map_buf;
	calib_memory_p->calib_hds_width = thm_desc->packed_raw_width >> 2;
	calib_memory_p->calib_hds_height = thm_desc->packed_raw_height;
	calib_memory_p->calib_hds_pitch = thm_desc->packed_raw_pitch >> 2;
	calib_memory_p->calib_hds_out =(void*)(tml_map_buf+calib_raw_size);
//	printf("calib_raw_out = %p\n", tml_map_buf);
//	printf("calib raw width = %d\n", calib_memory_p->calib_raw_width);
//	printf("calib raw height = %d\n", calib_memory_p->calib_raw_height);
//	printf("calib raw pitch = %d\n", calib_memory_p->calib_raw_pitch);
//	printf("calib hds width = %d\n", calib_memory_p->calib_hds_width);
//	printf("calib hds pitch = %d\n", calib_memory_p->calib_hds_pitch);
	return 0;
}
static void gpio_clr(u8 gpio_id)
{
	int direction;
	char buf[128];

	snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/direction", gpio_id);
	direction = open(buf, O_WRONLY);
	if (direction < 0) {
		printf("%s: Can't open direction sys file!\n", __func__);
		goto gpio_clr_exit;
	}
	snprintf(buf, sizeof(buf), "low");
	if(write(direction, buf, sizeof(buf))<0){
		printf("write gpio_clr error\n");
	}
	close(direction);

gpio_clr_exit:
	return;
}
static void gpio_set(u8 gpio_id)
{
	int direction;
	char buf[128];

	snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/direction", gpio_id);
	direction = open(buf, O_WRONLY);
	if (direction < 0) {
		printf("%s: Can't open direction sys file!\n", __func__);
		goto gpio_set_exit;
	}
	snprintf(buf, sizeof(buf), "high");
	if(write(direction, buf, sizeof(buf))<0){
		printf("write gpio set error\n");
	}
	close(direction);

gpio_set_exit:
	return;
}

static int gpio_init(u8 gpio_id)
{
	int _export, direction;
	char buf[128];

	_export = open("/sys/class/gpio/export", O_WRONLY);
	if (_export < 0) {
		printf("%s: Can't open export sys file!\n", __func__);
		goto gpio_config_exit;
	}
	snprintf(buf, sizeof(buf), "%d", gpio_id);
	if(write(_export, buf, sizeof(buf))<0){
		printf("write gpio error\n");
	}
	close(_export);

	snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/direction", gpio_id);
	direction = open(buf, O_WRONLY);
	if (direction < 0) {
		printf("%s: Can't open direction sys file!\n", __func__);
		goto gpio_config_exit;
	}
	snprintf(buf, sizeof(buf), "out");
	if(write(direction, buf, sizeof(buf))<0){
		printf("write gpio error\n");
	}
	close(direction);

gpio_config_exit:
	return 0;
}

static void tml_sensor_ctrl(int fd_iav,int ON_OFF)
{
	printf("ON_OFF[%d]\n",ON_OFF);

	if (ON_OFF) {
		gpio_set(MOTOR_N1);
		gpio_clr(MOTOR_P1);
		usleep(100000);
		gpio_clr(MOTOR_N1);
	} else {
		gpio_clr(MOTOR_N1);
		gpio_set(MOTOR_P1);
	}
	usleep(1000*100);
}
int capture_tml_raw_data(int fd_iav,tml_calib_info_t* p_calib,int num,int chan_index)
{
	struct iav_querydesc query_desc;
	struct iav_tmlbufdesc *thm_desc;
	int i;
	int rval = 0;
	int calib_raw_size;
	if(num>MAX_CALIB_FRAME){
		printf("tml cali raw num=%d is larger than max=%d\n",num,MAX_CALIB_FRAME);
		return -1;
	}
	for(i = 0; i < num; i++) {
		memset(&query_desc, 0, sizeof(query_desc));
		query_desc.qid = IAV_DESC_TML;
		thm_desc = &query_desc.arg.tml;
		thm_desc->chan_id = chan_index;
		if (ioctl(fd_iav, IAV_IOC_QUERY_DESC, &query_desc) < 0) {
			perror("IAV_IOC_QUERY_DESC");
			return rval = -1;
		}
		calib_raw_size = thm_desc->packed_raw_pitch * thm_desc->packed_raw_height;
		memcpy(p_calib->calib_raw_in[i], (void*)(dsp_user_start + thm_desc->packed_raw_offset), calib_raw_size);
	}
	return rval;
}
static int clean_for_tml_calib(tml_calib_info_t* p_calib_info)
{
	int i ;
	for(i = 0; i < MAX_CALIB_FRAME; i++) {
		if(p_calib_info->calib_raw_in[i] != NULL){
			free(p_calib_info->calib_raw_in[i]);
			p_calib_info->calib_raw_in[i] =NULL;
		}
	}

	munmap((void*)dsp_user_start, dsp_user_size);

	return 0;
}
static int tml_execute(int fd_iav,int chan_index,tml_calib_info_t* p_calib_info,tml_proc_config_t* p_tpoc_cfg)
{
	uintptr img_user_start =0;
	u32 img_buff_size =0;
	if(img_get_mem_info(&img_user_start,&img_buff_size)<0){
		printf("img_get_mem_info failed\n");
		return -1;
	}
	struct iav_tml_proc_cfg tml_proc;
	tml_proc.cid = IAV_TML_PROC_CALIB;
	tml_proc.channel_id = chan_index;
	tml_proc.arg.calib.invert = p_tpoc_cfg->invert;
	tml_proc.arg.calib.raw_pid = IAV_PART_IMG;
	tml_proc.arg.calib.hds_pid = IAV_PART_IMG;
	tml_proc.arg.calib.raw_offset = (uintptr)p_calib_info->calib_raw_out -img_user_start;
	tml_proc.arg.calib.hds_offset = (uintptr)p_calib_info->calib_hds_out-img_user_start;
	tml_proc.arg.calib.raw_pitch = p_calib_info->calib_raw_pitch;
	tml_proc.arg.calib.hds_pitch = p_calib_info->calib_hds_pitch;

	if(ioctl(fd_iav, IAV_IOC_SET_TML_CONFIG, &tml_proc)<0) {
		perror("IAV_IOC_SET_TML_CONFIG");
		return -1;
	}
	wait_irq_count(1);//fix me , to make sure cmd take effect
	tml_proc.cid = IAV_TML_PROC_ALPHA;
	tml_proc.channel_id = chan_index;
	tml_proc.arg.alpha.alpha = p_tpoc_cfg->alpha;
	if(ioctl(fd_iav, IAV_IOC_SET_TML_CONFIG, &tml_proc)<0) {
		perror("IAV_IOC_SET_TML_CONFIG");
		return -1;
	}

	return 0;
}
int destroy_tml_ctrl_loop()
{
	exit_tml_proc_loop_flag =1;
	return 0;
}
static int kbhit(void)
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
	}
	else if (retval)
	{
		return 1;
	}
	return 0;
}

static int do_tml_calib(int fd_iav,int chan_index ,tml_proc_config_t* p_tpoc_cfg)
{
	tml_calib_info_t calib_info;
	if(prepare_for_tml_calib(fd_iav,&calib_info,p_tpoc_cfg,chan_index) < 0) {
		printf("prepare tml calib memory failed.\n");
		return -1;
	}
	capture_tml_raw_data(fd_iav,&calib_info,p_tpoc_cfg->raw_num,chan_index);
	img_tml_calibration(&calib_info);
	tml_execute(fd_iav,chan_index,&calib_info,p_tpoc_cfg);
	if(clean_for_tml_calib(&calib_info)<0) {
		printf("release tml calib memory failed.\n");
		return -1;
	}
	printf("------------------------->do_tml_calib done\n");
	return 0;
}
static int fast_calib_count = 0;
int create_tml_ctrl_loop(int fd_iav,int chan_num,img_config_info_t* p_img_cfg,tml_proc_config_t* p_tpoc_cfg)
{
	#if 0
	int chan_index=0;
	int frequecy = 0;
	gpio_init(MOTOR_N1);
	gpio_init(MOTOR_P1);
	for (chan_index = 0; chan_index < chan_num; chan_index++) {
		if(p_tpoc_cfg[chan_index].invert){
			tml_sensor_ctrl(fd_iav,0);
			do_tml_calib(fd_iav,chan_index,&p_tpoc_cfg[chan_index]);
			tml_sensor_ctrl(fd_iav,1);
		}
	}
	while(!exit_tml_proc_loop_flag){
		for (chan_index = 0; chan_index < chan_num; chan_index++) {
			if(p_tpoc_cfg[chan_index].invert){
				switch(p_tpoc_cfg[chan_index].calib_mode){
					case TML_CALIB_MODE_AUTO:
						if(fast_calib_count < 5){
							fast_calib_count++;
							printf("do calib fastly\n");
							frequecy = 6*33;
						}else{
							frequecy = p_tpoc_cfg[chan_index].frequecy;
						}
						tml_wait_irq_count(fd_iav,chan_num,frequecy);
						tml_sensor_ctrl(fd_iav,0);
						do_tml_calib(fd_iav,chan_index,&p_tpoc_cfg[chan_index]);
						tml_sensor_ctrl(fd_iav,1);
						break;
					case TML_CALIB_MODE_MANUAL_FOR_BLACK_BODY:
						if(kbhit()){
							char key =getchar();
							if(key=='t'){
								printf("Calib start\n");
								do_tml_calib(fd_iav,chan_index,&p_tpoc_cfg[chan_index]);
								printf("Calib done\n");
							}
						}
						break;
					case TML_CALIB_MODE_MANUAL_FOR_APERTURE:
						if(kbhit()){
							char key =getchar();
							if(key=='t'){
								printf("Calib start\n");
								tml_sensor_ctrl(fd_iav,0);
								do_tml_calib(fd_iav,chan_index,&p_tpoc_cfg[chan_index]);
								tml_sensor_ctrl(fd_iav,1);
								printf("Calib done\n");
							}
						}
						break;
					default:
						printf("please check p_tpoc_cfg's calib mode\n");
						return -1;
				}
			}
		}
	}
	#endif
	return 0;
}
#endif
