/*******************************************************************************
 * img_flow_calibration.c
 *
 * History:
 *    2020/08/27 - [Teng Huang] created file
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
#include <sys/ioctl.h>
#include <sys/mman.h>

#include "iav_ioctl.h"
#include "ambas_imgproc_arch.h"
#include "img_struct_arch.h"
#include "img_api_arch.h"
#include "img_flow_func.h"
#include "img_flow_api.h"
#include "img_flow_calibration.h"
#include "AmbaDSP_ImgFilter.h"
#include "AmbaDSP_ImgUtility.h"

static calib_config_t calib_cfg = {0};
extern img_gen_info_t amba_img_flow_info;
extern int calc_3a_timing(int fd_iav,img_config_info_t* p_img_cfg,img_vin_info_t* p_vin_info,int vin_channel_num);
extern const sensor_t amba_3a_supported_sensors[];
extern int get_amba_3a_supported_sensor_list_size();
static const line_t calib_50hz_lines[CALIB_AE_LINE_NUM] = {	//change aperture setting if need
		{
		{{SHUTTER_1BY32000, ISO_100, APERTURE_AUTO}}, {{SHUTTER_1BY100, ISO_100,APERTURE_AUTO}}
		},

		{
		{{SHUTTER_1BY100, ISO_100, APERTURE_AUTO}}, {{SHUTTER_1BY100, ISO_300, APERTURE_AUTO}}
		},

		{
		{{SHUTTER_1BY50, ISO_100, APERTURE_AUTO}}, {{SHUTTER_1BY50, ISO_800,APERTURE_AUTO}}
		},

		{
		{{SHUTTER_1BY25, ISO_100, APERTURE_AUTO}}, {{SHUTTER_1BY25, ISO_800,APERTURE_AUTO}}
		}
};

static const line_t calib_60hz_lines[CALIB_AE_LINE_NUM] = {	//change aperture setting if need
		{
		{{SHUTTER_1BY32000, ISO_100, APERTURE_AUTO}}, {{SHUTTER_1BY120, ISO_100,APERTURE_AUTO}}
		},

		{
		{{SHUTTER_1BY120, ISO_100, APERTURE_AUTO}}, {{SHUTTER_1BY120, ISO_300, APERTURE_AUTO}}
		},

		{
		{{SHUTTER_1BY60, ISO_100, APERTURE_AUTO}}, {{SHUTTER_1BY60, ISO_800,APERTURE_AUTO}}
		},

		{
		{{SHUTTER_1BY30, ISO_100, APERTURE_AUTO}}, {{SHUTTER_1BY30, ISO_800,APERTURE_AUTO}}
		}
};

static void get_sensor_name(char* p_sensor_name, size_t size, u32 sensor_id)
{
	int sensor_list_size =get_amba_3a_supported_sensor_list_size();
	for(int i=0;i<sensor_list_size;i++){
		if(sensor_id == amba_3a_supported_sensors[i].sensor_id){
			strncpy(p_sensor_name, amba_3a_supported_sensors[i].name, size - 1);
			break;
		}
	}
}

static int load_param_from_file(calib_param_t* p_calib_param, calib_config_t* p_calib_cfg)
{
	char sensor_name[32], filename[128], filename_ca[128];
	int i, index, ret = 0, channel_id = p_calib_cfg->chan_id;
	size_t load_data_size = sizeof(awb_param_t) + sizeof(lsc_param_t) + sizeof(bpc_param_t);

	if(!p_calib_param) {
		printf("NULL load_param pointer!\n");
		ret = -1;
		goto EXIT;
	}

	u16 *cali_data = (u16 *)malloc(load_data_size);
	if(!cali_data) {
		printf("malloc cali_data mem failed!\n");
		ret = -1;
		goto EXIT;
	}

	//for(index=0; index<vin_channel_num; index++) {
	index = channel_id;
	get_sensor_name(sensor_name, sizeof(sensor_name), p_calib_cfg->vin_aaa_info[index].aaa_info.sensor_id);
	snprintf(filename, sizeof(filename),"%s/%s_cali_param.txt", CALIB_PARAM_PATH, sensor_name);

	FILE *fp = fopen(filename, "r");
	if(!fp) {
		printf("open calidata_file failed\n");
		ret = -1;
		goto RELEASE;
	}

	u16 whole_param_num = load_data_size / sizeof(u16);
	for(i = 0; i < whole_param_num; i++) {
		if(fscanf(fp, "%hu%*[^\n]", cali_data + i) < 0) {
			printf("wrong cali_param format\n");
			fclose(fp);
			ret = -1;
			goto RELEASE;
		}
	}
	if(fscanf(fp, "%d%*[^\n]", &p_calib_param->ca[index].ca_enable)<0){
		p_calib_param->ca[index].ca_enable = 0;
	}
	fclose(fp);

	//printf("ca_enable = %d\n", p_calib_param->ca[index].ca_enable);
	memcpy(&p_calib_param->awb[index], cali_data, sizeof(awb_param_t));
	memcpy(&p_calib_param->lsc[index], cali_data+sizeof(awb_param_t)/sizeof(u16), sizeof(lsc_param_t));
	memcpy(&p_calib_param->bpc[index], cali_data+(sizeof(awb_param_t)+sizeof(lsc_param_t))/sizeof(u16), sizeof(bpc_param_t));

	if(p_calib_param->ca[index].ca_enable){

		snprintf(filename_ca,sizeof(filename_ca),"%s/%s_cali_ca_param.txt", CALIB_CA_PARAM_PATH, sensor_name);
		FILE *fp_ca = fopen(filename_ca, "r");
		if(!fp_ca) {
			printf("open cali_ca_file failed\n");
			ret = -1;
			goto RELEASE;
		}

		if((fscanf(fp_ca, "%lf%*[^\n]", &p_calib_param->ca[index].sensor_cellsize)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].sensor_startx)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].sensor_starty)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].sensor_width)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].sensor_height)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].tblength)<0)){
			printf("wrong cali_ca_param format\n");
			fclose(fp_ca);
			ret = -1;
			goto RELEASE;
		}
		int ca_table_length = p_calib_param->ca[index].tblength;
		p_calib_param->ca[index].rrealtbl = (double *)malloc(ca_table_length * sizeof(double));
		p_calib_param->ca[index].brealtbl = (double *)malloc(ca_table_length * sizeof(double));
		p_calib_param->ca[index].expectbl = (double *)malloc(ca_table_length * sizeof(double));
		for (i=0; i< ca_table_length; i++){
			if(fscanf(fp_ca, "%lf%*[^\n]", &p_calib_param->ca[index].rrealtbl[i])<0){
				printf("wrong cali_ca_param format\n");
				fclose(fp_ca);
				ret = -1;
				goto RELEASE;
			}
		}
		for (i=0; i< ca_table_length; i++){
			if(fscanf(fp_ca, "%lf%*[^\n]", &p_calib_param->ca[index].brealtbl[i])<0){
				printf("wrong cali_ca_param format\n");
				fclose(fp_ca);
				ret = -1;
				goto RELEASE;
			}
		}
		for (i=0; i< ca_table_length; i++){
			if(fscanf(fp_ca, "%lf%*[^\n]", &p_calib_param->ca[index].expectbl[i])<0){
				printf("wrong cali_ca_param format\n");
				fclose(fp_ca);
				ret = -1;
				goto RELEASE;
			}
		}
		if((fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].centerx)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].centery)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].compensateratio)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].rratio)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].tilewidth)<0)||
		(fscanf(fp_ca, "%d%*[^\n]", &p_calib_param->ca[index].tileheight)<0)){
			printf("wrong cali_ca_param format\n");
			fclose(fp_ca);
			ret = -1;
			goto RELEASE;
		}
		fclose(fp_ca);
	}

	//}

RELEASE:
	free(cali_data);
EXIT:
	return ret;
}

int map_calib_bsb(int fd_iav, u8** dsp_mem, size_t *dsp_size)
{
	struct iav_querymem query_mem;
	struct iav_mem_part_info *part_info;

	memset(&query_mem, 0, sizeof(query_mem));
	query_mem.mid = IAV_MEM_PARTITION;
	part_info = &query_mem.arg.partition;
	part_info->pid = IAV_PART_DSP;
	if (ioctl(fd_iav, IAV_IOC_QUERY_MEMBLOCK, &query_mem) < 0) {
		perror("IAV_IOC_QUERY_MEMBLOCK");
		return -1;
	}

	size_t map_size = part_info->mem.length;
	u8* map_mem = mmap(NULL, map_size, PROT_READ, MAP_SHARED, fd_iav, part_info->mem.addr);
	if (map_mem == MAP_FAILED) {
		perror("mmap IAV_PART_DSP failed\n");
		return -1;
	}

	*dsp_mem = map_mem;
	*dsp_size = map_size;

	return 0;
}

int unmap_calib_bsb(u8* dsp_mem, size_t dsp_size)
{
	if(NULL == dsp_mem)
		return -1;

	return munmap(dsp_mem, dsp_size);
}

static int switch_lsc_ae_config(calib_config_t* p_calib_cfg, lsc_param_t* lsc_param)
{
	int index;
	u32 update_channel = 0;
	u16 ae_target_ratio[IMG_MAX_VIN_CHANNEL_NUM];
	ae_lines_config_t ae_line_cfg[IMG_MAX_VIN_CHANNEL_NUM];

	int channel_id = p_calib_cfg->chan_id;
	int fd_iav = p_calib_cfg->fd_iav;

	/* for calibration, only support linear */
	line_t tmp_lines[CALIB_AE_LINE_NUM];
	//for(index=0; index<vin_channel_num; index++) {
	index = channel_id;
	update_channel |= (1<<index);
	ae_target_ratio[index] = lsc_param[index].ae_target_ratio;
	memset(&ae_line_cfg[index], 0, sizeof(ae_lines_config_t));
	ae_line_cfg[index].ae_line_info[0].line_belt = CALIB_AE_LINE_NUM;
	ae_line_cfg[index].ae_line_info[0].line_num = CALIB_AE_LINE_NUM;
	if(lsc_param[index].flicker_mode == 50)
		memcpy(tmp_lines, calib_50hz_lines, CALIB_AE_LINE_NUM * sizeof(line_t));
	else if(lsc_param[index].flicker_mode == 60)
		memcpy(tmp_lines, calib_60hz_lines, CALIB_AE_LINE_NUM * sizeof(line_t));
	else {
		printf("LSC flicker_mode param set error!\n");
		return -1;
	}
	if(img_format_ae_line(fd_iav, tmp_lines, CALIB_AE_LINE_NUM,
			p_calib_cfg->vin_aaa_info[index].aaa_info.agc_step, index) < 0) {
		printf("lsc img_format_ae_line error!\n");
		return -1;
	}
	memcpy(ae_line_cfg[index].ae_line_info[0].lines,
				tmp_lines, CALIB_AE_LINE_NUM * sizeof(line_t));
	//}

	if(img_set_ae_target_ratio(ae_target_ratio, update_channel) < 0) {
		printf("lsc img_set_ae_target_ratio error!\n");
		return -1;
	}

	if(img_set_ae_exp_lines(ae_line_cfg, update_channel) < 0) {
		printf("lsc img_set_ae_exp_lines error!\n");
		return -1;
	}

	return 0;
}
/*
static int lsc_get_sensor_gain(calib_config_t* p_calib_cfg, struct vindev_agc* agc_info, int index)
{
	int fd_iav = p_calib_cfg->fd_iav;

	if(!agc_info) {
		printf("Null agc_info pointer!\n");
		return -1;
	}

	agc_info[index].vsrc_id = p_calib_cfg->img_config[index].vsrc_id;
	printf("[%d]vsrc_id=%d\n",index,p_calib_cfg->img_config[index].vsrc_id);
	if(ioctl(fd_iav, IAV_IOC_VIN_GET_AGC, &agc_info[index]) < 0) {
		printf("IAV_IOC_VIN_GET_AGC error in calib\n");
		return -1;
	}
	return 0;
}*/

static int lsc_get_sensor_gain(calib_config_t* p_calib_cfg, struct vindev_agc* agc_info)
{
	int index, fd_iav = p_calib_cfg->fd_iav;
	int vin_channel_num = p_calib_cfg->vin_chan_num;

	if(!agc_info) {
		printf("Null agc_info pointer!\n");
		return -1;
	}

	for(index=0; index<vin_channel_num; index++) {
		agc_info[index].vsrc_id = p_calib_cfg->img_config[index].vsrc_id;
		agc_info[index].vsrc_ctx = p_calib_cfg->img_config[index].vsrc_ctx_info.context_id;
		if(ioctl(fd_iav, IAV_IOC_VIN_GET_AGC, &agc_info[index]) < 0) {
			printf("IAV_IOC_VIN_GET_AGC error in calib\n");
			return -1;
		}
	}

	return 0;
}

void disable_calib_aaa_all(int chan_id)
{
	int aaa_enable[IMG_MAX_VIN_CHANNEL_NUM];
	u32 update_channel = 0;

	update_channel |= (1<<chan_id);
	aaa_enable[chan_id] = 0;

    img_enable_ae(aaa_enable, update_channel);
    img_enable_awb(aaa_enable, update_channel);
    img_enable_af(aaa_enable, update_channel);
    img_enable_adj(aaa_enable, update_channel);
}

static int awb_calib_get_current_gain(wb_gain_t* wb_gain, int channel_id)
{
	int index;
	u32 update_channel = 0;
	update_channel |= (1<<channel_id);

	if(!wb_gain) {
		printf("Null get wb_gain pointer!\n");
		return -1;
	}

	awb_work_method_t m[CONFIG_AMBARELLA_MAX_CHANNEL_NUM];
	m[channel_id] = AWB_MANUAL;

	if(img_set_awb_method(m, update_channel) < 0) {
		printf("img_set_awb_manual error!\n");
		return -1;
	}
	printf("Wait to get current White Balance Gain...\n");
	sleep(5);

	img_get_awb_manual_gain(wb_gain);
	index = channel_id;
	printf("CHN[%d] Current Red Gain %d, Green Gain %d, Blue Gain %d.\n", index,
		wb_gain[index].r_gain, wb_gain[index].g_gain, wb_gain[index].b_gain);

	m[index] = AWB_NORMAL;

	if(img_set_awb_method(m, update_channel) < 0) {
		printf("img_set_awb_normal error!\n");
		return -1;
	}

	return 0;
}


static int awb_calib_check_diff_threshold(wb_gain_t* wb_gain, awb_param_t* awb_param, int channel_id, int ct_mode)
{
	int index , r_diff, g_diff, b_diff;

	if(!wb_gain) {
		printf("Null check wb_gain pointer!\n");
		return -1;
	}

	index = channel_id;
	u16 threshold = awb_param[index].calib_threshold;
	if(!ct_mode) {	//low CT
		r_diff = wb_gain[index].r_gain - awb_param[index].low_red_target;
		g_diff = wb_gain[index].g_gain - awb_param[index].low_green_target;
		b_diff = wb_gain[index].b_gain - awb_param[index].low_blue_target;
	} else {	//high CT
		r_diff = wb_gain[index].r_gain - awb_param[index].high_red_target;
		g_diff = wb_gain[index].g_gain - awb_param[index].high_green_target;
		b_diff = wb_gain[index].b_gain - awb_param[index].high_blue_target;
	}
	if(ABS(r_diff)>threshold || ABS(g_diff)>threshold || ABS(b_diff)>threshold) {
		printf("VIN[%d] awb_cali_diff over threshold, R_diff:%d, G_diff:%d, B_diff:%d\n",
			index,r_diff,g_diff,b_diff);
		return -1;
	}


	return 0;
}

/*static int awb_calib_write_gain_to_file(wb_gain_t* wb_gain, int vin_channel_num, int ct_mode)
{
	int index;
	FILE *fp_awb;
	char filename[256];

	if(!wb_gain) {
		printf("Null write wb_gain pointer!\n");
		return -1;
	}

	if(!ct_mode) //low CT
		snprintf(filename, sizeof(filename),"%s/low_ct_cali_awb.bin", CALIB_DATA_PATH);
	else	//high CT
		snprintf(filename, sizeof(filename),"%s/high_ct_cali_awb.bin", CALIB_DATA_PATH);

	if((fp_awb = fopen(filename, "w")) == NULL) {
		printf("awb_calib file open error!\n");
		return -1;
    }

	for(index=0;index<vin_channel_num;index++) {
		if(fprintf(fp_awb, "%u,%u,%u\n", wb_gain[index].r_gain, wb_gain[index].g_gain, wb_gain[index].b_gain) < 0) {
			printf("awb calib file write error!\n");
			fclose(fp_awb);
			return -1;
		}
	}
	fclose(fp_awb);

	return 0;
}*/
static void feed_awb_calib_data(img_calib_awb_info_t* calib_awb_ct, wb_gain_t* wb_gain, awb_param_t* awb_param, int chan_id, int ct_mode)
{
	calib_awb_ct->format_id = AMBA_FORMAT;
	calib_awb_ct->calib_awb_info.org_wb_b = wb_gain[chan_id].b_gain;
	calib_awb_ct->calib_awb_info.org_wb_r = wb_gain[chan_id].r_gain;
	if(!ct_mode){
		calib_awb_ct->calib_awb_info.ref_wb_b = awb_param[chan_id].low_blue_target;
		calib_awb_ct->calib_awb_info.ref_wb_r = awb_param[chan_id].low_red_target;
	}
	else{
		calib_awb_ct->calib_awb_info.ref_wb_b = awb_param[chan_id].high_blue_target;
		calib_awb_ct->calib_awb_info.ref_wb_r = awb_param[chan_id].high_red_target;
	}
}

static int awb_calib_write_gain_to_file(wb_gain_t* wb_gain, awb_param_t* awb_param, int channel_id, int ct_mode)
{
	int fp_awb = -1;
	char filename[256];
	img_calib_awb_info_t calib_awb_ct = {0};
	if(!wb_gain) {
		printf("Null write wb_gain pointer!\n");
		return -1;
	}

	if(!ct_mode) //low CT
		snprintf(filename, sizeof(filename),"%s/vin%d_low_ct_cali_awb.bin", CALIB_DATA_PATH, channel_id);
	else	//high CT
		snprintf(filename, sizeof(filename),"%s/vin%d_high_ct_cali_awb.bin", CALIB_DATA_PATH, channel_id);

    if((fp_awb = open(filename, O_CREAT | O_TRUNC | O_WRONLY, 0777)) < 0){
		printf("awb_calib file open error!\n");
		return -1;
    }

	feed_awb_calib_data(&calib_awb_ct, wb_gain, awb_param, channel_id, ct_mode);
	//printf("calib_awb_ct.calib_awb_info.org_wb_b = %d\n",calib_awb_ct.calib_awb_info.org_wb_b);
	if(write(fp_awb, &calib_awb_ct, sizeof(img_calib_awb_info_t)) < 0) {
			printf("awb calib file write error!\n");
			close(fp_awb);
			return -1;
	}

	close(fp_awb);

	return 0;
}

static u16* get_raw_capture(int fd_iav,raw_cap_config_t* p_raw_cap_cfg)
{
	size_t dsp_size;
	u8* dsp_mem = NULL;

	if(map_calib_bsb(fd_iav, &dsp_mem, &dsp_size) < 0) {
		perror("mmap bpc_mem failed!\n");
		return NULL;
	}

	printf("allocate mem for %d x %d\n", p_raw_cap_cfg->cap_size, p_raw_cap_cfg->cap_count);
	u8* tmp_buf = malloc(p_raw_cap_cfg->cap_size* p_raw_cap_cfg->cap_count);
	if(tmp_buf == NULL) {
		perror("malloc bpc raw mem failed!\n");
		return NULL;
	}

	memset(tmp_buf, 0,p_raw_cap_cfg->cap_size* p_raw_cap_cfg->cap_count);

	u32 i=0;
	u8* wp = tmp_buf;
	for(i=0; i<p_raw_cap_cfg->cap_count; i++) {
		wait_irq_count(1);
		memcpy(wp, dsp_mem + p_raw_cap_cfg->addr_offset, p_raw_cap_cfg->cap_size);
		wp += p_raw_cap_cfg->cap_size;
	}
	wp = tmp_buf;

	if(unmap_calib_bsb(dsp_mem, dsp_size) < 0)
		perror("unmap bpc_mem failed\n");

	u16* cap_buff =(u16*)malloc(p_raw_cap_cfg->cap_size * p_raw_cap_cfg->cap_count);
	if(cap_buff == NULL) {
		perror("malloc bpc calc mem failed!\n");
		return NULL;
	}
	memcpy(cap_buff,tmp_buf,p_raw_cap_cfg->cap_size * p_raw_cap_cfg->cap_count);

	free(tmp_buf);
	return cap_buff;
}

int get_calib_vig_config(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param, vignette_calc_t* p_vig_calc_setup, int index)
{
	ik_static_blc_level_t black_level;
	if(ik_get_exp0_frontend_static_blc(index, &black_level)) {
		printf("Get black_level failed for vin%d\n", index);
		return -1;
	}

	p_vig_calc_setup->black_level = black_level;
	p_vig_calc_setup->bayer_pattern = p_calib_cfg->vin_aaa_info[index].aaa_info.bayer_pattern;
	p_vig_calc_setup->compensate_ratio = p_calib_param->lsc[index].compensate_ratio;
	p_vig_calc_setup->manual_centerx = p_calib_param->lsc[index].manual_centerx;
	p_vig_calc_setup->manual_centery = p_calib_param->lsc[index].manual_centery;
	p_vig_calc_setup->manual_strength = p_calib_param->lsc[index].manual_strength;

	return 0;
}

/*static void feed_lsc_calib_data(img_calib_vig_correction_info_t* calib_lsc, ik_calib_vignette_info_t *p_vig_result)
{
	calib_lsc->format_id = AMBA_FORMAT;
	for(int i = 0; i<4; i++)
		for(int j = 0; j<128; j++)
		{
			calib_lsc->calib_vig_info.vig_gain_tbl_B[i][j] = (uint16)p_vig_result->vig_gain_tbl_B[i][j];
			calib_lsc->calib_vig_info.vig_gain_tbl_Gr[i][j] = (uint16)p_vig_result->vig_gain_tbl_Gr[i][j];
			calib_lsc->calib_vig_info.vig_gain_tbl_Gb[i][j] = (uint16)p_vig_result->vig_gain_tbl_Gb[i][j];
			calib_lsc->calib_vig_info.vig_gain_tbl_R[i][j] = (uint16)p_vig_result->vig_gain_tbl_R[i][j];
		}
	calib_lsc->calib_vig_info.num_radial_bins_coarse = (uint8)p_vig_result->num_radial_bins_coarse;
	calib_lsc->calib_vig_info.size_radial_bins_coarse_log = (uint8)p_vig_result->size_radial_bins_coarse_log;
	calib_lsc->calib_vig_info.num_radial_bins_fine = (uint8)p_vig_result->num_radial_bins_fine;
	calib_lsc->calib_vig_info.size_radial_bins_fine_log = (uint8)p_vig_result->size_radial_bins_fine_log;
	calib_lsc->calib_vig_info.model_center_x_R= (uint16)p_vig_result->model_center_x_R;
	calib_lsc->calib_vig_info.model_center_y_R= (uint16)p_vig_result->model_center_y_R;
	calib_lsc->calib_vig_info.model_center_x_Gr = (uint16)p_vig_result->model_center_x_Gr;
	calib_lsc->calib_vig_info.model_center_y_Gr = (uint16)p_vig_result->model_center_y_Gr;
	calib_lsc->calib_vig_info.model_center_x_Gb = (uint16)p_vig_result->model_center_x_Gb;
	calib_lsc->calib_vig_info.model_center_y_Gb = (uint16)p_vig_result->model_center_y_Gb;
	calib_lsc->calib_vig_info.model_center_x_B = (uint16)p_vig_result->model_center_x_B;
	calib_lsc->calib_vig_info.model_center_y_B = (uint16)p_vig_result->model_center_y_B;
}*/

void generate_vignette_bin(calib_config_t* p_calib_cfg, img_calib_vig_correction_info_t *p_vig_result, int cali_mode)
{
	char filename[256];
	int index, fd_lenshading = -1;
	//sint fd_iav = p_calib_cfg->fd_iav;
	int channel_id = p_calib_cfg->chan_id;
	//img_calib_vig_correction_info_t calib_lens_shading = {0};

	//size_t dsp_size;
	//u8* dsp_mem = NULL;
	//if(map_calib_bsb(fd_iav, &dsp_mem, &dsp_size) < 0) {
	//	perror("mmap lsc_mem failed!\n");
	//	return;
	//}
	//for(index=0; index<vin_channel_num; index++) {
	index = channel_id;
	u32 vin_width = p_calib_cfg->img_config[index].raw_width;
	u32 vin_height = p_calib_cfg->img_config[index].raw_height;
	if(cali_mode == CALIB_VIGNET)
		snprintf(filename, sizeof(filename),"%s/vin%d_%ux%u_cali_lens_shading.bin", CALIB_DATA_PATH, index, vin_width, vin_height);
	else if(cali_mode == CALIB_VIGNET_LOW_CT)
		snprintf(filename, sizeof(filename),"%s/vin%d_%ux%u_cali_low_ct_lens_shading.bin", CALIB_DATA_PATH, index, vin_width, vin_height);
	else if(cali_mode == CALIB_VIGNET_HIGH_CT)
		snprintf(filename, sizeof(filename),"%s/vin%d_%ux%u_cali_high_ct_lens_shading.bin", CALIB_DATA_PATH, index, vin_width, vin_height);
	//printf("p_vig_result.vig_gain_tbl_B[][2] = %d,%d,%d,%d\n", p_vig_result->vig_gain_tbl_B[0][2], p_vig_result->vig_gain_tbl_B[1][2], p_vig_result->vig_gain_tbl_B[2][2], p_vig_result->vig_gain_tbl_B[3][2]);
	//feed_lsc_calib_data(&calib_lens_shading, p_vig_result);
	//printf("vig_result->num_radial_bins_coarse = %d\n", calib_lens_shading.calib_vig_info.num_radial_bins_coarse);
	//printf("vig_result->size_radial_bins_coarse_log = %d\n", calib_lens_shading.calib_vig_info.size_radial_bins_coarse_log);
	//printf("vig_result->num_radial_bins_fine = %d\n", calib_lens_shading.calib_vig_info.num_radial_bins_fine);
	//printf("vig_result->size_radial_bins_fine_log = %d\n", calib_lens_shading.calib_vig_info.size_radial_bins_fine_log);
	//printf("calib_lens_shading.vig_gain_tbl_B[][2] = %d,%d,%d,%d\n", calib_lens_shading.calib_vig_info.vig_gain_tbl_B[0][2], calib_lens_shading.calib_vig_info.vig_gain_tbl_B[1][2], calib_lens_shading.calib_vig_info.vig_gain_tbl_B[2][2], calib_lens_shading.calib_vig_info.vig_gain_tbl_B[3][2]);

	if((fd_lenshading = open(filename, O_CREAT | O_TRUNC | O_WRONLY, 0777)) < 0) {
		printf("lsc result file open error!\n");
		//unmap_calib_bsb(dsp_mem, dsp_size);
		return;
	}
	if(write(fd_lenshading, p_vig_result, sizeof(img_calib_vig_correction_info_t)) < 0) {
		printf("vignette result write error!\n");
		//unmap_calib_bsb(dsp_mem, dsp_size);
		close(fd_lenshading);
		return;
	}
	close(fd_lenshading);
	//}
	//unmap_calib_bsb(dsp_mem, dsp_size);
	printf("Calculate vignette Done\n");
}

static int get_vsrc_vin_id(int fd_iav, u32 vsrc_id)
{
	struct vindev_devinfo vin_info = {0};

	vin_info.vsrc_id = vsrc_id;
	if (ioctl(fd_iav, IAV_IOC_VIN_GET_DEVINFO, &vin_info) < 0) {
		perror("IAV_IOC_VIN_GET_DEVINFO error\n");
		return -1;
	}

	return vin_info.vinc_id;
}

static u32 get_raw_size(int fd_iav, struct iav_querydesc* p_raw_info, struct iav_rawbufdesc *p_rawbuf_desc, int index, int is_bpc_mode, calib_config_t* p_calib_cfg)
{
	u32 raw_size;
	u32 raw_pitch;
	memset(p_raw_info, 0, sizeof(struct iav_querydesc));
	p_raw_info->qid = IAV_DESC_RAW;
	p_rawbuf_desc->vin_id = get_vsrc_vin_id(fd_iav, p_calib_cfg->img_config[index].vsrc_id);
	if(ioctl(fd_iav, IAV_IOC_QUERY_DESC, p_raw_info) < 0) {
		if (errno == EINTR) {
		// skip to do nothing
		} else {
			printf("lsc IAV_IOC_QUERY_DESC error!\n");
			return 0xffff;
		}
	}
	if (is_bpc_mode == 1)
		raw_pitch = ROUND_UP(p_rawbuf_desc->width/8, 32);
	else
		raw_pitch = p_rawbuf_desc->pitch;

	raw_size= raw_pitch * p_rawbuf_desc->height;
	return raw_size;
}

static int get_splice_num(int fd_iav, struct iav_querydesc* p_raw_info, struct iav_rawbufdesc *p_rawbuf_desc, calib_config_t* p_calib_cfg)
{
	int num = 1;
	memset(p_raw_info, 0, sizeof(struct iav_querydesc));
	p_raw_info->qid = IAV_DESC_RAW;
	p_rawbuf_desc->vin_id = get_vsrc_vin_id(fd_iav, p_calib_cfg->img_config[0].vsrc_id);
	if(ioctl(fd_iav, IAV_IOC_QUERY_DESC, p_raw_info) < 0) {
		printf("lsc get splice num, IAV_IOC_QUERY_DESC error!\n");
		return -1;
	}
	num = p_rawbuf_desc->height / p_calib_cfg->img_config[0].raw_height;
	return num;
}

static void feed_raw_data(u16 *buf1, u16 *buf2, calib_config_t* p_calib_cfg, int index, int splice_num)
{
	int height = p_calib_cfg->img_config[index].raw_height;
	int width = p_calib_cfg->img_config[index].raw_width;
	for(int i = 0; i < height; i++ ){
		memcpy(buf1 + i * width, buf2 + i * width * splice_num + index * width, width * 2);
	}
}

#if 0
void calculate_vignette_calibration(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param)
{
	int fd_iav = p_calib_cfg->fd_iav;
	//int vin_channel_num = p_calib_cfg->vin_chan_num;
	int channel_id = p_calib_cfg->chan_id;
	int index;

	size_t dsp_size;
	u8* dsp_mem = NULL;
	if(map_calib_bsb(fd_iav, &dsp_mem, &dsp_size) < 0) {
		perror("mmap lsc_mem failed!\n");
		return;
	}

	if(!p_calib_param) {
		printf("Null calib_param pointer!\n");
		return;
	}
	if(switch_lsc_ae_config(p_calib_cfg, p_calib_param->lsc) < 0) {
		unmap_calib_bsb(dsp_mem, dsp_size);
		return;
	}
	sleep(3); //wait AE stable

	struct vindev_agc agc_info[CONFIG_AMBARELLA_MAX_CHANNEL_NUM];
	index = channel_id;
    while(1) {
		int check_cnt = 1;
		if(lsc_get_sensor_gain(p_calib_cfg, agc_info) < 0) {
			printf("return");
			return;
		}
		int sensor_gain = (agc_info[index].agc >> 24);
		printf("vin[%d] sensor gain = %d. ", index, sensor_gain);
		if(sensor_gain > 11) {  //agc 12dB
			printf("Light is too low, please turn the light box a little strong.\n");
		} else {
			printf("Light strength is okay.\n");
			check_cnt--;
		}
		if(!check_cnt)
			break;
		else
			sleep(1);
    }

	disable_calib_aaa_all(index);
	if(p_calib_cfg->img_config[index].amba_aaa_flow_type != AMBA_AAA_FLOW_FOR_LINEAR) {
		printf("Please switch vin%d to linear mode with same resolution to calculate lens shading!\n",index);
		unmap_calib_bsb(dsp_mem, dsp_size);
		return;
	}
	struct iav_querydesc raw_info;
	struct iav_rawbufdesc *p_rawbuf_desc = &raw_info.arg.raw;
	u32 raw_size;
	int splice_num = 1;
	splice_num = get_splice_num(fd_iav, &raw_info, p_rawbuf_desc, p_calib_cfg);
	printf("splice_num = %d\n", splice_num);
	if(splice_num == 1)
		raw_size = get_raw_size(fd_iav,&raw_info,p_rawbuf_desc,index,0,p_calib_cfg);
	else if(splice_num == -1){
		unmap_calib_bsb(dsp_mem, dsp_size);
		return;
	}
	else{
		raw_size = get_raw_size(fd_iav,&raw_info,p_rawbuf_desc,0,0,p_calib_cfg);
	}
	u16 *raw_buff = (u16 *)malloc(raw_size);
	if(raw_buff == NULL) {
		printf("Not enough memory for read out raw buffer!\n");
		unmap_calib_bsb(dsp_mem, dsp_size);
		return;
	}
	memset(raw_buff, 0, raw_size);
	memcpy(raw_buff, dsp_mem + p_rawbuf_desc->raw_addr_offset, raw_size);

	vignette_calc_t vig_calc_setup;
	if(get_calib_vig_config(p_calib_cfg, p_calib_param, &vig_calc_setup, index)<0){
		printf("get calib vig config error!\n");
		unmap_calib_bsb(dsp_mem, dsp_size);
		free(raw_buff);
		return;
	}
	u16 *raw_buff_t= (u16 *)malloc(raw_size/splice_num);
	if(raw_buff_t == NULL) {
		printf("Not enough memory for read out raw_t buffer!\n");
		unmap_calib_bsb(dsp_mem, dsp_size);
		free(raw_buff);
		return;
	}

	if(splice_num != 1){
		feed_raw_data(raw_buff_t, raw_buff, p_calib_cfg, index, splice_num);
		/*int fd_lenshading = -1;
		char filename[] ="new.raw";
		if((fd_lenshading = open(filename, O_CREAT | O_TRUNC | O_WRONLY, 0777)) < 0) {
			printf("file open error!\n");
			return;
		}
		if((write(fd_lenshading, raw_buff_t, raw_size/splice_num)) < 0) {
			printf(" write error!\n");
			close(fd_lenshading);
			return;
		}
		close(fd_lenshading);*/
		vig_calc_setup.raw_address = raw_buff_t;
	}
	else
		vig_calc_setup.raw_address = raw_buff;
	vig_calc_setup.raw_width = p_rawbuf_desc->width;
	vig_calc_setup.raw_height = p_rawbuf_desc->height / splice_num;
	vig_calc_setup.raw_pitch = p_rawbuf_desc->pitch;
	img_calib_vig_correction_info_t vig_result;
	if(img_calc_vignette(&vig_calc_setup, &vig_result) < 0) {
		printf("img_calc_vignette error!\n");
		unmap_calib_bsb(dsp_mem, dsp_size);
		free(raw_buff);
		free(raw_buff_t);

		return;
	}
	generate_vignette_bin(p_calib_cfg, &vig_result);
	free(raw_buff);
	free(raw_buff_t);
	unmap_calib_bsb(dsp_mem, dsp_size);
	printf("Calculate Lens Shading Done\n");
}
#endif

static int get_vignette_raw_buffer(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param, u32 output_raw_size, void* output_raw)
{
	int ret = 0;
	int fd_iav = p_calib_cfg->fd_iav;
	int channel_id = p_calib_cfg->chan_id;
	int index = channel_id;
	struct iav_querydesc raw_info;
	struct iav_rawbufdesc *p_rawbuf_desc = &raw_info.arg.raw;
	int splice_num = 1;
	u32 raw_size = 0;
	size_t dsp_size;
	u8* dsp_mem = NULL;
	u16* raw_buff = NULL;
	u16* raw_buff_t = NULL;

	do{
		if(map_calib_bsb(fd_iav, &dsp_mem, &dsp_size) < 0) {
			perror("mmap lsc_mem failed!\n");
			ret = -1;
			break;
		}

		if(switch_lsc_ae_config(p_calib_cfg, p_calib_param->lsc) < 0) {
			printf("switch_lsc_ae_config failed\n");
			ret = -1;
			break;
		}
		sleep(3); //wait AE stable

		struct vindev_agc agc_info[CONFIG_AMBARELLA_MAX_CHANNEL_NUM];
		while(1) {
			int check_cnt = 1;
			if(lsc_get_sensor_gain(p_calib_cfg, agc_info) < 0) {
				printf("lsc_get_sensor_gain failed\n");
				ret = -1;
				break;
			}
			int sensor_gain = (agc_info[index].agc >> 24);
			printf("vin[%d] sensor gain = %d. ", index, sensor_gain);
			if(sensor_gain > 11) {  //agc 12dB
				printf("Light is too low, please turn the light box a little strong.\n");
			} else {
				printf("Light strength is okay.\n");
				check_cnt--;
			}
			if(!check_cnt){
				break;
			}else{
				sleep(1);
			}
		}
		if(ret == -1){
			break;
		}

		disable_calib_aaa_all(index);
		if(p_calib_cfg->img_config[index].amba_aaa_flow_type != AMBA_AAA_FLOW_FOR_LINEAR) {
			printf("Please switch vin%d to linear mode with same resolution to calculate lens shading!\n",index);
			ret = -1;
			break;
		}
		splice_num = get_splice_num(fd_iav, &raw_info, p_rawbuf_desc, p_calib_cfg);
		printf("splice_num = %d\n", splice_num);
		if(splice_num!=1 && splice_num!=p_calib_cfg->vin_chan_num){
			printf("Warning: please use the raw file of single channel to calibrate lens shading\n");
			printf("Example: test_aaa_service -c 1 -N 2 -r /root/lens_shading.raw\n");
		}
		if(splice_num == 1){
			raw_size = get_raw_size(fd_iav,&raw_info,p_rawbuf_desc,index,0,p_calib_cfg);
		}else if(splice_num == -1){
			ret = -1;
			break;
		}else{
			raw_size = get_raw_size(fd_iav,&raw_info,p_rawbuf_desc,0,0,p_calib_cfg);
		}
		raw_buff = (u16 *)malloc(raw_size);
		if(raw_buff == NULL) {
			printf("Not enough memory for read out raw buffer!\n");
			ret = -1;
			break;
		}
		memset(raw_buff, 0, raw_size);
		memcpy(raw_buff, dsp_mem + p_rawbuf_desc->raw_addr_offset, raw_size);

		raw_buff_t= (u16 *)malloc(raw_size/splice_num);
		if(raw_buff_t == NULL) {
			printf("Not enough memory for read out raw_t buffer!\n");
			ret = -1;
			break;
		}

		if(splice_num != 1){
			feed_raw_data(raw_buff_t, raw_buff, p_calib_cfg, index, splice_num);
			if((raw_size/splice_num) != output_raw_size){
				printf("Error: raw size is wrong. Please enable --raw-capture.\n");
				ret = -1;
				break;
			}
			memcpy(output_raw, raw_buff_t, output_raw_size);
		}else{
			if(raw_size != output_raw_size){
				printf("Error: raw size is wrong; Please enable --raw-capture.\n");
				ret = -1;
				break;
			}
			memcpy(output_raw, raw_buff, output_raw_size);
		}
	}while(0);

	if(raw_buff != NULL){
		free(raw_buff);
		raw_buff = NULL;
	}

	if(raw_buff_t != NULL){
		free(raw_buff_t);
		raw_buff_t = NULL;
	}

	if(dsp_mem != NULL){
		unmap_calib_bsb(dsp_mem, dsp_size);
		dsp_mem = NULL;
	}

	return ret;
}

static int read_vignette_raw_file(char* filename, int raw_size, void* p_raw)
{
	int fd_raw = -1;
	int count = 0;

	if(access(filename, 0)<0){
		printf("Can't find %s\n", filename);
		return -1;
	}

	if ((fd_raw = open(filename, O_RDONLY, 0)) < 0) {
		printf("failed to open\n");
		return -1;
	}

	if ((count = read(fd_raw, p_raw, raw_size)) != raw_size) {
		printf("read %s error\n", filename);
		if(fd_raw > 0){
			close(fd_raw);
			fd_raw  = -1;
		}
		return -1;
	}

	close(fd_raw);
	printf("Load vignette calibration raw file %s\n", filename);

	return 0;
}

void calculate_vignette_calibration(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param)
{
	if(!p_calib_param){
		printf("Null calib_param pointer!\n");
		return;
	}

	int channel_id = p_calib_cfg->chan_id;
	int index = channel_id;
	u32 vig_input_raw_size = 0;
	u16* p_vignette_raw = NULL;
	vignette_calc_t vig_calc_setup = {0};
	img_calib_vig_correction_info_t vig_result = {0};

	do{
		vig_calc_setup.raw_width = p_calib_cfg->img_config[index].raw_width;
		vig_calc_setup.raw_height = p_calib_cfg->img_config[index].raw_height;
		vig_calc_setup.raw_pitch = p_calib_cfg->img_config[index].raw_pitch;
		if(get_calib_vig_config(p_calib_cfg, p_calib_param, &vig_calc_setup, index)<0){
			printf("get calib vig config error!\n");
			break;
		}

		vig_input_raw_size = vig_calc_setup.raw_width*vig_calc_setup.raw_height*sizeof(u16);
		p_vignette_raw = (u16*)malloc(vig_input_raw_size);
		if(p_vignette_raw == NULL){
			printf("Not enough memory.\n");
			break;
		}

		if(p_calib_cfg->p_raw_file == NULL){
			if(get_vignette_raw_buffer(p_calib_cfg, p_calib_param, vig_input_raw_size, p_vignette_raw) < 0){
				printf("get_vignette_raw_buffer failed\n");
				break;
			}
		}else{
			if(read_vignette_raw_file(p_calib_cfg->p_raw_file, vig_input_raw_size, p_vignette_raw) < 0){
				printf("read_vignette_raw_file failed\n");
				break;
			}
		}
		vig_calc_setup.raw_address = p_vignette_raw;

		if(img_calc_vignette(&vig_calc_setup, &vig_result) < 0) {
			printf("img_calc_vignette error!\n");
			break;
		}

		generate_vignette_bin(p_calib_cfg, &vig_result, p_calib_cfg->work_mode);
	}while(0);

	if(p_vignette_raw != NULL){
		free(p_vignette_raw);
		p_vignette_raw = NULL;
	}

	printf("Calculate Lens Shading Done\n");
}

void calculate_awb_calibration(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param, int ct_mode)
{
	wb_gain_t wb_gain[IMG_MAX_VIN_CHANNEL_NUM];
	//int vin_channel_num = p_calib_cfg->vin_chan_num;
	int channel_id = (int)p_calib_cfg->chan_id;

	if(awb_calib_get_current_gain(wb_gain, channel_id) < 0)
		return;

	if(awb_calib_check_diff_threshold(wb_gain, p_calib_param->awb, channel_id, ct_mode) < 0)
		return;

	if(awb_calib_write_gain_to_file(wb_gain, p_calib_param->awb, channel_id, ct_mode) < 0)
		return;

	printf("Calculate AWB Calibration Gain Done\n");
}

void get_calib_bpc_config(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param, raw_cap_config_t* p_raw_cap_cfg, badpix_cal_t* p_badpixel_detect_algo, int index, int bpc_type)
{
	p_calib_cfg = p_calib_cfg;
	if(bpc_type == BRIGHT_BAD_PIXEL) {	//bright
		p_raw_cap_cfg->cap_count = p_calib_param->bpc[index].bright_raw_cap_count;
		p_badpixel_detect_algo->block_w = p_calib_param->bpc[index].bright_block_width;
		p_badpixel_detect_algo->block_h = p_calib_param->bpc[index].bright_block_height;
		p_badpixel_detect_algo->upper_thres = p_calib_param->bpc[index].bright_up_threshold;
		p_badpixel_detect_algo->lower_thres = p_calib_param->bpc[index].bright_low_threshold;
	} else {	//dark
		p_raw_cap_cfg->cap_count = p_calib_param->bpc[index].dark_raw_cap_count;
		p_badpixel_detect_algo->block_w = p_calib_param->bpc[index].dark_block_width;
		p_badpixel_detect_algo->block_h = p_calib_param->bpc[index].dark_block_height;
		p_badpixel_detect_algo->upper_thres = p_calib_param->bpc[index].dark_up_threshold;
		p_badpixel_detect_algo->lower_thres = p_calib_param->bpc[index].dark_low_threshold;
	}
	return;
}

static void bad_pixel_calc(int fd_iav,badpix_cal_t* p_badpixel_detect_algo,raw_cap_config_t* p_raw_cap_cfg)
{
	u16* src_ptr = NULL;
	u32* dest_ptr = NULL;
	u32 i = 0, j = 0, bpc_num = 0;

	u32 width =p_raw_cap_cfg->cap_width;
	u32 height =p_raw_cap_cfg->cap_height;
	u32 raw_size =p_raw_cap_cfg->cap_size;

	u16* raw_buf = get_raw_capture(fd_iav,p_raw_cap_cfg);
	if(raw_buf == NULL)
		return;

	u32* raw_sum_buf = (u32 *)malloc(raw_size * 2);
	if(raw_sum_buf == NULL) {
		perror("malloc bpc sum mem failed!\n");
		return;
	}
	memset(raw_sum_buf, 0, raw_size * 2);

	for (i = 0; i < p_raw_cap_cfg->cap_count; i++){
		dest_ptr = raw_sum_buf;
		src_ptr = raw_buf+i*height * width;
		for(j = 0;j<height * width;j++){
			*(dest_ptr++) += *(src_ptr++);
		}
	}

	p_badpixel_detect_algo->cap_width =width;
	p_badpixel_detect_algo->cap_height =height;
	p_badpixel_detect_algo->raw_buff =raw_sum_buf;
	p_badpixel_detect_algo->threshold_mode =BADPIXEL_THRESHOLD_RELATIVE_TO_AVERAGE;
	bpc_num = img_cali_bad_pixel(p_badpixel_detect_algo);
	printf("Total number is %d\n",bpc_num);

	if(raw_sum_buf != NULL){
		free(raw_sum_buf);
		raw_sum_buf = NULL;
	}
	if(raw_buf != NULL){
		free(raw_buf);
		raw_buf = NULL;
	}
}

int set_suitable_bpc_ae(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param, int index, int bpc_type)
{
	int fd_iav = p_calib_cfg->fd_iav;
	u32 agc_index, shutter_row;
	sleep(1);

	disable_calib_aaa_all(index);
	if(bpc_type == BRIGHT_BAD_PIXEL) {
		agc_index = p_calib_param->bpc[index].bright_agc_index;
		shutter_row = p_calib_param->bpc[index].bright_shutter_row;
	} else {
		agc_index = p_calib_param->bpc[index].dark_agc_index;
		shutter_row = p_calib_param->bpc[index].dark_shutter_row;
	}
	if(img_set_sensor_agc(fd_iav, agc_index, index) < 0) {
		printf("failed to set agc_index\n");
		return -1;
	}
	if(img_set_sensor_shutter(fd_iav, shutter_row, index) < 0) {
		printf("failed to set sht_row\n");
		return -1;
	}
	wait_irq_count(5);
	return 0;
}

void generate_bpc_bin(calib_config_t* p_calib_cfg, u8 *fpn_map_addr, u32 fpn_map_size, int index, int bpc_type)
{
	int fd_bpc = -1;
	char filename[256];
	u32 cap_width = p_calib_cfg->img_config[index].raw_width;
	u32 cap_height = p_calib_cfg->img_config[index].raw_height;

	if(bpc_type == BRIGHT_BAD_PIXEL)
		snprintf(filename, sizeof(filename),"%s/vin%d_%ux%u_bright_bad_pixel.bin", CALIB_DATA_PATH, index, cap_width, cap_height);
	else
		snprintf(filename, sizeof(filename),"%s/vin%d_%ux%u_dark_bad_pixel.bin", CALIB_DATA_PATH, index, cap_width, cap_height);

	if((fd_bpc = open(filename, O_CREAT | O_TRUNC | O_WRONLY, 0777)) < 0) {
		printf("map file open error!\n");
		return;
	}
	if(write(fd_bpc, fpn_map_addr, fpn_map_size) < 0) {
		printf("fpn_map_addr write error!\n");
		close(fd_bpc);
		return;
	}
	close(fd_bpc);

	fpn_map_addr += fpn_map_size;
	return;
}

void calculate_bad_pixel_calibration(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param, int bpc_type)
{
	int index;
	int fd_iav = p_calib_cfg->fd_iav;
	int vin_channel_num = p_calib_cfg->vin_chan_num;

	size_t fpn_buf_length = 0;
	uintptr_t fpn_start_addr = 0;
	img_get_sbp_buf(&fpn_start_addr, &fpn_buf_length);
	if(!fpn_start_addr || !fpn_buf_length) {
		perror("get_sbp_buf failed\n");
		return;
	}
	u8 *fpn_map_addr = (u8 *)fpn_start_addr;
	for(index=0; index<vin_channel_num; index++)
	{
		if(p_calib_cfg->img_config[index].amba_aaa_flow_type != AMBA_AAA_FLOW_FOR_LINEAR) {
			printf("Please switch to linear mode with same resolution to calculate bad pixel!\n");
			return;
		}
		if (set_suitable_bpc_ae(p_calib_cfg, p_calib_param, index, bpc_type)<0){
			printf("set suitable bpc ae error!\n");
			return;
		}
		struct iav_querydesc raw_info;
		struct iav_rawbufdesc *p_rawbuf_desc = &raw_info.arg.raw;
		u32 fpn_map_size;
		fpn_map_size = get_raw_size(fd_iav,&raw_info,p_rawbuf_desc,index,1,p_calib_cfg);
		printf("fpn_map_size = %d\n",fpn_map_size);

		if((uintptr_t)fpn_map_addr+fpn_map_size > fpn_start_addr+fpn_buf_length) {
			printf("BPC buf size %lu is not enough!\n", fpn_buf_length);
			return;
		}
		memset(fpn_map_addr, 0, fpn_map_size);
		raw_cap_config_t raw_cap_cfg;
		badpix_cal_t badpixel_detect_algo;
		raw_cap_cfg.addr_offset = p_rawbuf_desc->raw_addr_offset;
		raw_cap_cfg.cap_size = p_rawbuf_desc->pitch*p_rawbuf_desc->height;
		raw_cap_cfg.cap_width = p_rawbuf_desc->width;
		raw_cap_cfg.cap_height = p_rawbuf_desc->height;
		badpixel_detect_algo.badpix_type = bpc_type;
		badpixel_detect_algo.badpixmap_buf = fpn_map_addr;
		get_calib_bpc_config(p_calib_cfg, p_calib_param, &raw_cap_cfg, &badpixel_detect_algo, index, bpc_type);
		bad_pixel_calc(fd_iav,&badpixel_detect_algo,&raw_cap_cfg);
		generate_bpc_bin(p_calib_cfg, fpn_map_addr, fpn_map_size, index, bpc_type);
	}
	printf("Calculate Bad Pixel Map Done\n");
}

void bad_pixel_map_merge(calib_config_t* p_calib_cfg)
{
	int index;
	char buf_in1[4096], buf_in2[4096], buf_out[4096];
	char bright_map_file[256], dark_map_file[256], bad_pixel_map_file[256];

	for(index=0; index<p_calib_cfg->vin_chan_num; index++) {
		u32 cap_width = p_calib_cfg->img_config[index].raw_width;
		u32 cap_height = p_calib_cfg->img_config[index].raw_height;

		snprintf(bright_map_file,sizeof(bright_map_file),"%s/vin%d_%ux%u_bright_bad_pixel.bin", CALIB_DATA_PATH, index, cap_width, cap_height);
		snprintf(dark_map_file,sizeof(dark_map_file),"%s/vin%d_%ux%u_dark_bad_pixel.bin", CALIB_DATA_PATH, index, cap_width, cap_height);
		snprintf(bad_pixel_map_file,sizeof(bad_pixel_map_file),"%s/vin%d_%ux%u_bad_pixel.bin", CALIB_DATA_PATH, index, cap_width, cap_height);

		int	fd_in1 = open(bright_map_file, O_RDONLY, 0);
		if(fd_in1 < 0){
			printf("%s: fopen %s file fail\n", __func__, bright_map_file);
			return;
		}

		int	fd_in2 = open(dark_map_file, O_RDONLY, 0);
		if(fd_in2 < 0){
			printf( "%s: fopen %s file fail\n", __func__, dark_map_file);
			close(fd_in1);
			return;
		}

		int	fsz_in1 = lseek(fd_in1, 0, SEEK_END);
		lseek(fd_in1, 0, SEEK_SET);
		int	fsz_in2 = lseek(fd_in2, 0, SEEK_END);
		lseek(fd_in2,0, SEEK_SET);

		// check if two bitmap file size is the same
		if(fsz_in1 != fsz_in2){
			printf("%s file size != %s file size", bright_map_file, dark_map_file);
			close(fd_in1);
			close(fd_in2);
			return;
		}

		int	fd_out = open(bad_pixel_map_file, O_CREAT | O_TRUNC | O_WRONLY, 0777);
		if(fd_out < 0){
			printf("%s: open %s file fail\n", __func__, bad_pixel_map_file);
			close(fd_in1);
			close(fd_in2);
			return;
		}

		int i, num_in1, num_in2, bcnt = 0;
		while(1) {
			memset(buf_in1, 0, sizeof(buf_in1));
			memset(buf_in2, 0, sizeof(buf_in2));
			memset(buf_out, 0, sizeof(buf_out));

			if((num_in1 = read(fd_in1, buf_in1, sizeof(buf_in1))) < 0){
				printf("%s: read %s file fail\n", __func__, bright_map_file);
				break;
			}
			if((num_in2 = read(fd_in2, buf_in2, sizeof(buf_in2))) < 0){
				printf("%s: read %s file fail\n",__func__,  dark_map_file);
				break;
			}
			if(num_in1 != num_in2){
				printf("%s: num_in1 != num_in2\n", __func__);
				break;
			}

			for (i=0; i<num_in1; i++)
				buf_out[i] = buf_in1[i] | buf_in2[i];

			if(num_in1 != write(fd_out, buf_out, num_in1)){
				printf("%s: write error!\n", __func__);
				break;
			}

			bcnt += num_in1;
			if(bcnt >= fsz_in1)
			    break;
		}

		close(fd_out);
		close(fd_in1);
		close(fd_in2);
	}

	printf("Merge Bad Pixel Map Done\n");
}

void get_calib_ca_config(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param, img_cal_ca_cfg_t* p_ca_calc_setup, int index)
{
	p_calib_cfg = p_calib_cfg;
	p_ca_calc_setup->cainfo.sensor_cellsize = p_calib_param->ca[index].sensor_cellsize;
	p_ca_calc_setup->cainfo.sensor_startx = p_calib_param->ca[index].sensor_startx;
	p_ca_calc_setup->cainfo.sensor_starty = p_calib_param->ca[index].sensor_starty;
	p_ca_calc_setup->cainfo.sensor_width = p_calib_param->ca[index].sensor_width;
	p_ca_calc_setup->cainfo.sensor_height = p_calib_param->ca[index].sensor_height;

	p_ca_calc_setup->cainfo.tblength = p_calib_param->ca[index].tblength;
	p_ca_calc_setup->cainfo.rrealtbl = p_calib_param->ca[index].rrealtbl;
	p_ca_calc_setup->cainfo.brealtbl = p_calib_param->ca[index].brealtbl;
	p_ca_calc_setup->cainfo.expectbl = p_calib_param->ca[index].expectbl;

	p_ca_calc_setup->cainfo.centerx = p_calib_param->ca[index].centerx;
	p_ca_calc_setup->cainfo.centery = p_calib_param->ca[index].centery;
	p_ca_calc_setup->cainfo.compensate_ratio = p_calib_param->ca[index].compensateratio;
	p_ca_calc_setup->cainfo.rratio = p_calib_param->ca[index].rratio;

	p_ca_calc_setup->vinsensorgeo.start_x = p_ca_calc_setup->cainfo.sensor_startx;
	p_ca_calc_setup->vinsensorgeo.start_y = p_ca_calc_setup->cainfo.sensor_starty;
	p_ca_calc_setup->vinsensorgeo.width = p_ca_calc_setup->cainfo.sensor_width;
	p_ca_calc_setup->vinsensorgeo.height = p_ca_calc_setup->cainfo.sensor_height;
	p_ca_calc_setup->vinsensorgeo.h_sub_sample.factor_num = 1;
	p_ca_calc_setup->vinsensorgeo.h_sub_sample.factor_den = 1;
	p_ca_calc_setup->vinsensorgeo.v_sub_sample.factor_num = 1;
	p_ca_calc_setup->vinsensorgeo.v_sub_sample.factor_den = 1;

	p_ca_calc_setup->tilewidth = p_calib_param->ca[index].tilewidth;
	p_ca_calc_setup->tileheight = p_calib_param->ca[index].tileheight;

	return;
}

void generate_ca_bin(calib_config_t* p_calib_cfg, calib_cawarp_info_t *p_ca_result)
{
	char filename[256];
	int index, fd_ca = -1;

	index = p_calib_cfg->chan_id;
	snprintf(filename, sizeof(filename),"%s/vin%d_cali_ca.bin", CALIB_DATA_PATH, index);
	if((fd_ca = open(filename, O_CREAT | O_TRUNC | O_WRONLY, 0777)) < 0) {
		printf("ca result file open error!\n");
		return;
	}
	if(write(fd_ca, &p_ca_result[index], sizeof(calib_cawarp_info_t)) < 0) {
		printf("vignette result write error!\n");
		close(fd_ca);
		return;
	}
	close(fd_ca);
	printf("Calculate CA Done\n");
}

void calculate_ca_calibration(calib_config_t* p_calib_cfg, calib_param_t* p_calib_param)
{
	int index = p_calib_cfg->chan_id;

	if(!p_calib_param) {
		printf("Null calib_param pointer!\n");
		return;
	}

	img_cal_ca_cfg_t ca_calc_setup;
	get_calib_ca_config(p_calib_cfg, p_calib_param, &ca_calc_setup, index);
	calib_cawarp_info_t ca_result;
	if(img_cal_ca_gen_separated_rbtbl(&ca_calc_setup,&ca_result) < 0) {
		printf("img_calc_ca error!\n");
		return;
	}
	printf("ca_result.hor_grid_num = %d\n", ca_result.hor_grid_num);
	generate_ca_bin(p_calib_cfg, &ca_result);
}

void do_calibration_process(calib_config_t* p_calib_cfg)
{
	calib_param_t calib_param;

	if(!p_calib_cfg) {
		printf("NULL calib_cfg pointer!\n");
		return;
	}
	if (p_calib_cfg->work_mode){
		if(load_param_from_file(&calib_param, p_calib_cfg) < 0){
			return;
		}
	}
	switch(p_calib_cfg->work_mode) {
	case CALIB_TIMING:
		calc_3a_timing(p_calib_cfg->fd_iav, p_calib_cfg->img_config, p_calib_cfg->vin_aaa_info, p_calib_cfg->vin_chan_num);
		break;
	case CALIB_VIGNET:
	case CALIB_VIGNET_LOW_CT:
	case CALIB_VIGNET_HIGH_CT:
		calculate_vignette_calibration(p_calib_cfg, &calib_param);
		break;
	case CALIB_AWB_LOW_TEMP:
		calculate_awb_calibration(p_calib_cfg, &calib_param, AWB_LOW_TEMPERATURE);
		break;
	case CALIB_AWB_HIGH_TEMP:
		calculate_awb_calibration(p_calib_cfg, &calib_param, AWB_HIGH_TEMPERATURE);
		break;
	case CALIB_BPC_BRIGHT_ONLY:
		calculate_bad_pixel_calibration(p_calib_cfg, &calib_param, BRIGHT_BAD_PIXEL);
		break;
	case CALIB_BPC_DARK_ONLY:
		calculate_bad_pixel_calibration(p_calib_cfg, &calib_param, DARK_BAD_PIXEL);
		break;
	case CALIB_BPC_MERGE_BRIGHT_AND_DARK:
		bad_pixel_map_merge(p_calib_cfg);
		break;
	case CALIB_CA:
		calculate_ca_calibration(p_calib_cfg, &calib_param);
		break;
	default:
		printf("Invalid Calibration Select!\n");
		return;
	}
}

int run_calibration_mode(u8 mode, u8 chan_id,  char* p_raw_file)
{
	int i=0;
	img_config_info_t img_config[IMG_MAX_VIN_CHANNEL_NUM];
	img_vin_info_t img_vin_info[IMG_MAX_VIN_CHANNEL_NUM];
	int fd_iav=amba_img_flow_info.fd_iav;
	int chan_num=amba_img_flow_info.chan_num;
	for (i = 0; i < chan_num; i++) {
		img_config[i] = amba_img_flow_info.flow_chan_pkg[i].img_cfg;
		img_vin_info[i].aaa_info = amba_img_flow_info.flow_chan_pkg[i].vin_aaa_info;
	}
	calib_cfg.work_mode = mode;
	calib_cfg.chan_id = chan_id;
	calib_cfg.fd_iav = fd_iav;
	calib_cfg.vin_chan_num = chan_num;
	calib_cfg.img_config = img_config;
	calib_cfg.vin_aaa_info = img_vin_info;
	calib_cfg.p_raw_file = p_raw_file;
	if(chan_id > chan_num-1){
		printf("channel id error!\n");
			return -1;
	}

	do_calibration_process(&calib_cfg);
	return 0;
}
