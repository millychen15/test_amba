/*******************************************************************************
 * test_raw_seq.c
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

#define _GNU_SOURCE

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>

#include <getopt.h>
#include <errno.h>
#include <basetypes.h>

#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/signal.h>

#include <iav_ioctl.h>


//#define VIN_ARRAY_SIZE	(8)
//static char * VIN_VSYNC = "/proc/ambarella/vin0_vsync";

typedef struct{
	int width_in_byte;
	int height;
	int pitch;
	int reserved;
}img_raw_desc_t;

static const char* short_options = "f:d:w:h:src:ymi:D";
static struct option long_options[] = {
	{"file", 1, 0, 'f'},
	{"stat", 0, 0, 's'},
	{"raw", 0, 0, 'r'},
	{"yuv", 0, 0, 'y'},
	{"me1", 0, 0, 'm'},
	{"decode-width", 1, 0, 'd'},
	{"width", 1, 0, 'w'},
	{"height", 1, 0, 'h'},
	{"count", 1, 0, 'c'},
	{"vin", 1, 0, 'i'},
	{"direct-io", 0, 0, 'D'},
	};
//static int raw_file_mode;
static int raw_cap_mode;
static int yuv_cap_mode;
static int me1_cap_mode;
static int direct_io;

static int stat_read_mode;
static char file_name[128];
static int raw_width;
static int raw_height;
static int cap_count;
static int vin;

static u8* dsp_mem;
static u32 dsp_size;

static int raw_init_param(int argc, char **argv)
{
	int ch;
	int option_index = 0;

	opterr = 0;
	while ((ch = getopt_long(argc, argv, short_options, long_options, &option_index)) != -1) {
		switch(ch) {
		case 'f':
			memcpy(file_name, optarg, 128);
			break;
//		case 'd':
//			decode_width = atoi(optarg);
//			break;
		case 'w':
			raw_width = atoi(optarg);
			break;
		case 'h':
			raw_height = atoi(optarg);
			break;
		case 's':
			stat_read_mode = 1;
			break;
		case 'r':
			raw_cap_mode = 1;
			break;
		case 'y':
			yuv_cap_mode = 1;
			break;
		case 'm':
			me1_cap_mode = 1;
			break;
		case 'c':
			cap_count = atoi(optarg);
			break;
		case 'i':
			vin = atoi(optarg);
			break;
		case 'D':
			direct_io = 1;
			break;
		default:
			printf("unknown option %c\n", ch);
			return -1;
		}
	}

	return 0;
}

struct hint_s {
	const char *arg;
	const char *str;
};

static const struct hint_s hint[] = {
	{"-i","\tvin_id"},
	{"-f","\tfilename"},
	{"-r","\tcapture raw"},
	{"-c","\tnumber of frames"},
	{"-D","\tdirect IO"}
};

static void usage()
{
	int i;
	printf("test_raw_seq usage:\n");
	int cnt = sizeof(hint)/sizeof(hint[0]);

	for(i=0; i<cnt; i++) {
		printf("%s %s\n", hint[i].arg, hint[i].str);
	}
	printf("Examples:\n");
	printf("  To save 10 raw files in /tmp/ folder on vinc 8.\n");
	printf("  > test_raw_seq -i 8 -r -f /tmp/raw -c 10\n");
	printf("  To save 10 raw files in /mnt/nvme/ folder on vinc 8 with direct IO.\n");
	printf("  > test_raw_seq -i 8 -r -f /mnt/nvme/raw -c 10 -D\n");
	printf("\n");
}

static int get_cap_size(int fd_iav, struct iav_querydesc* desc)
{
	if (ioctl(fd_iav, IAV_IOC_QUERY_DESC, desc) < 0) {
		perror("IAV_IOC_QUERY_DESC");
		return -1;
	}

	return 0;
}

#if 0
static int get_raw_size(int fd_iav, iav_raw_info_t* p_raw_info)
{

	if (ioctl(fd_iav, IAV_IOC_READ_RAW_INFO, p_raw_info) < 0) {
		perror("IAV_IOC_IMG_READ_RAW_INFO");
		return -1;
	}

	printf("raw pattern %d width %d height %d\n", p_raw_info->bayer_pattern, p_raw_info->width, p_raw_info->height);
	return 0;
}

static int get_yuv_size(int fd_iav, iav_yuv_buffer_info_ex_t* yuv_info)
{
	yuv_info->source = 0;
	if (ioctl(fd_iav, IAV_IOC_READ_YUV_BUFFER_INFO_EX, yuv_info) < 0) {
		perror("IAV_IOC_READ_YUV_BUFFER_INFO_EX");
		return -1;
	}

	printf("yuv width %d height %d, pitch %d format %d\n", yuv_info->width, yuv_info->height, yuv_info->pitch, yuv_info->format);
	return 0;
}

static int get_me1_size(int fd_iav, iav_me1_buffer_info_ex_t* me1_info)
{
	me1_info->source = 0;
	if (ioctl(fd_iav, IAV_IOC_READ_ME1_BUFFER_INFO_EX, me1_info) < 0) {
		perror("IAV_IOC_READ_ME1_BUFFER_INFO_EX");
		return -1;
	}

	printf("me1 width %d height %d, pitch %d\n", me1_info->width, me1_info->height, me1_info->pitch);
	return 0;
}
#endif

static int raw_need_crop(img_raw_desc_t* p_img_raw_desc)
{
	int ret=0;

	if(raw_cap_mode){
		if(p_img_raw_desc->pitch > p_img_raw_desc->width_in_byte){
			ret = 1;
		}
	}

	return ret;
}

static void get_vc_mode(int fd_iav, int* is_vc_mode)
{
	struct vin_global_info vsrc_info={0};
	struct vindev_devinfo vin_info={0};
	u32 vsrc_idx=0;

	if(ioctl(fd_iav, IAV_IOC_VIN_GET_GLOBAL_INFO, &vsrc_info) < 0){
		perror("IAV_IOC_QUERY_DESC");
	}

	for(vsrc_idx=0; vsrc_idx<8*sizeof(vsrc_info.vsrc_map[0]); vsrc_idx++){
		if(!(vsrc_info.vsrc_map[vin] & (1 << vsrc_idx))){
			continue;
		}

		vin_info.vsrc_id = vsrc_idx;
		if(ioctl(fd_iav, IAV_IOC_VIN_GET_DEVINFO, &vin_info) < 0){
			perror("IAV_IOC_VIN_GET_DEVINFO\n");
		}

		*is_vc_mode = vin_info.is_vc_hdr;
		// printf("vin_id %d, vsrc_map %d, vsrc_id %d, is_vc_mode %d\n",
		// 		vin, vsrc_info.vsrc_map[vin], vsrc_idx, vin_info.is_vc_hdr);

		return;
	}
}

static void crop_raw_buffer(int is_vc_mode, img_raw_desc_t* p_img_raw_desc, u8* src, int* size)
{
	int row=0, col=0;
	int count=0;
	int ratio=0;
	int height = p_img_raw_desc->height, width = p_img_raw_desc->width_in_byte;
	int pitch = p_img_raw_desc->pitch;

	if(is_vc_mode){
		ratio = pitch / width;
		height = height * ratio;
		pitch = pitch / ratio;
		// printf("ratio %d, height %d, width %d, pitch %d\n", ratio, height, width, pitch);
	}

	for(row=0; row<height; row++){
		for(col=0; col<width; col++){
			src[count] = src[row*pitch + col];
			count++;
		}
	}

	*size = height * width;
}

static int save_2file(int fd_iav, u8* src, int size, int cnt, char* fn, char* suffix, img_raw_desc_t* p_img_raw_desc)
{
	int fd_raw=-1;
	int is_vc_mode=0;
	char pic_file_name[256];
	int file_size = size;

	snprintf(pic_file_name, sizeof(pic_file_name), "%s_%d.%s", fn, cnt, suffix);
	if(direct_io){
		fd_raw = open(pic_file_name, O_WRONLY | O_CREAT | O_TRUNC | O_DIRECT, 0777);
	}else{
		fd_raw = open(pic_file_name, O_WRONLY | O_CREAT | O_TRUNC, 0777);
	}

	if(raw_need_crop(p_img_raw_desc)){
		get_vc_mode(fd_iav, &is_vc_mode);
		crop_raw_buffer(is_vc_mode, p_img_raw_desc, src, &file_size);
	}

	if(write(fd_raw, src, file_size) < 0){
		perror("write(save_raw)");
		return -1;
	}

	printf("  %s picture size %d written to %s\n", suffix, file_size, pic_file_name);
	close(fd_raw);

	return 0;
}

static int save_raw2mem_direct_io(int fd_iav, int i, char* file_name, char* suffix)
{
	struct iav_querydesc desc={0};
	struct iav_rawbufdesc* raw_desc=NULL;
	img_raw_desc_t img_raw_desc={0};
	int size=0;
	struct timeval start_time={0};
	struct timeval end_time={0};

	desc.qid = IAV_DESC_RAW;
	raw_desc = &desc.arg.raw;
	raw_desc->vin_id = vin;
	raw_desc->skip_cache_sync = 1;
	if(ioctl(fd_iav, IAV_IOC_QUERY_DESC, &desc) < 0){
		perror("IAV_IOC_QUERY_DESC");
		return -1;
	}

	size = raw_desc->pitch*raw_desc->height;
	img_raw_desc.width_in_byte = raw_desc->width_in_byte;
	img_raw_desc.height = raw_desc->height;
	img_raw_desc.pitch = raw_desc->pitch;

	gettimeofday(&start_time, NULL);
	save_2file(fd_iav, dsp_mem+raw_desc->raw_addr_offset, size, i, file_name, suffix, &img_raw_desc);
	gettimeofday(&end_time, NULL);

	printf("raw_desc->seq_num = %d; time duration = %ld us; \n",
			raw_desc->seq_num,
			(end_time.tv_sec * 1000000 + end_time.tv_usec) - (start_time.tv_sec * 1000000 + start_time.tv_usec));
	return 0;
}

static int save_raw2mem(int fd_iav, u8* mem, u32* p_frame_seq)
{
	struct iav_querydesc desc={0};
	struct iav_rawbufdesc* raw_desc=NULL;
	int size=0;
	u32 last_frame_seq = *p_frame_seq;

	desc.qid = IAV_DESC_RAW;
	raw_desc = &desc.arg.raw;
	raw_desc->vin_id = vin;
	raw_desc->skip_cache_sync = 1;
	if (ioctl(fd_iav, IAV_IOC_QUERY_DESC, &desc) < 0) {
		perror("IAV_IOC_QUERY_DESC");
		return -1;
	}
	size = raw_desc->pitch*raw_desc->height;
	memcpy(mem, dsp_mem+raw_desc->raw_addr_offset, size);

	if(last_frame_seq != 0){
		if(raw_desc->seq_num != (last_frame_seq + 1)){
			printf("  Drop %d frame(s).\n", raw_desc->seq_num - last_frame_seq - 1);
		}
	}
	*p_frame_seq = raw_desc->seq_num;

	return 0;
}

static int save_yuv2mem(int fd_iav, u8* mem)
{
	struct iav_querydesc desc;
	struct iav_canvasdesc *canvas_desc;
	struct iav_yuv_cap* yuv_cap;
	u8 *in = NULL, *out = NULL;
	int i;
	int width, height, pitch;

	memset(&desc, 0, sizeof(desc));
	desc.qid = IAV_DESC_CANVAS;
	canvas_desc = &desc.arg.canvas;
	/* FIXME: Use canvas 0 for Main buffer YUV capture */
	canvas_desc->canvas_id = 0;
	if (ioctl(fd_iav, IAV_IOC_QUERY_DESC, &desc) < 0) {
		perror("IAV_IOC_QUERY_DESC");
		return -1;
	}

	yuv_cap = &canvas_desc->yuv;

	if (yuv_cap->pitch == yuv_cap->width) {
		memcpy(mem, dsp_mem+yuv_cap->y_addr_offset, yuv_cap->width * yuv_cap->height);
		out = mem + yuv_cap->width * yuv_cap->height;
	}
	else {
		in = dsp_mem + yuv_cap->y_addr_offset;
		out = mem;
		for (i = 0; i < (int)yuv_cap->height; i++) {		//row
			memcpy(out, in, yuv_cap->width);
			in += yuv_cap->pitch;
			out += yuv_cap->width;
		}
	}

	width = yuv_cap->width / 2;
	height = yuv_cap->height / 2;
	pitch = yuv_cap->pitch / 2;

	for (i = 0; i < height; ++i)
		memcpy(out + i * width * 2, dsp_mem + yuv_cap->uv_addr_offset + i * pitch * 2, width * 2);


	return 0;
}

static int save_me12mem(int fd_iav, u8* mem)
{
	struct iav_querydesc desc;
	struct iav_canvasdesc *canvas_desc;
	struct iav_me_cap* me1_cap;
	u8 *in = NULL, *out = NULL;
	int i;
//	int width, height, pitch;

	memset(&desc, 0, sizeof(desc));
	desc.qid = IAV_DESC_CANVAS;
	canvas_desc = &desc.arg.canvas;
	/* FIXME: Use canvas 0 for Main buffer ME1 capture */
	canvas_desc->canvas_id = 0;
	if (ioctl(fd_iav, IAV_IOC_QUERY_DESC, &desc) < 0) {
		perror("IAV_IOC_QUERY_DESC");
		return -1;
	}
	me1_cap = &canvas_desc->me1;

	if (me1_cap->pitch == me1_cap->width) {
		memcpy(mem, dsp_mem + me1_cap->data_addr_offset, me1_cap->width * me1_cap->height);
	} else {
		in = dsp_mem + me1_cap->data_addr_offset;
		out = mem;
		for (i = 0; i < (int)me1_cap->height; i++) {		//row
			memcpy(out, in, me1_cap->width);
			in += me1_cap->pitch;
			out += me1_cap->width;
		}
	}

	return 0;

}

int map_bsb(int fd_iav)
{
	struct iav_querymem query_mem = {0};
	struct iav_mem_part_info *part_info = NULL;

	memset(&query_mem, 0, sizeof(query_mem));
	query_mem.mid = IAV_MEM_PARTITION;
	part_info = &query_mem.arg.partition;
	if (direct_io) {
		part_info->pid = IAV_PART_RAW_POOL;
	} else {
		part_info->pid = IAV_PART_DSP;
	}
	if (ioctl(fd_iav, IAV_IOC_QUERY_MEMBLOCK, &query_mem) < 0) {
		perror("IAV_IOC_QUERY_MEMBLOCK");
		return -1;
	}

	dsp_size = part_info->mem.length;
	dsp_mem = mmap(NULL, dsp_size, PROT_READ, MAP_SHARED, fd_iav, part_info->mem.addr);
	if (dsp_mem == MAP_FAILED) {
		perror("mmap (%d) failed: %s\n");
		return -1;
	}

	return 0;
}

static int run_in_direct_io_mode(int fd_iav)
{
	int i=0;
	char suffix[8];
	snprintf(suffix, sizeof(suffix), "raw");

	for(i=0; i<cap_count; i++){
		save_raw2mem_direct_io(fd_iav, i, file_name, suffix);
	}

	return 0;
}

static int run_in_normal_cap_mode(int fd_iav)
{
	int i=0;
	char suffix[8];
	struct iav_querydesc query_desc={0};
	struct iav_rawbufdesc *raw_desc=NULL;
	struct iav_yuv_cap *yuv_cap=NULL;
	struct iav_me_cap *me1_cap=NULL;
	img_raw_desc_t img_raw_desc={0};
	u8* cap_buf=NULL;
	u8* wp=NULL;
	u32 cap_size=0;
	u32 last_frame_seq=0;

	if(raw_cap_mode){
		query_desc.qid = IAV_DESC_RAW;
		raw_desc = &query_desc.arg.raw;
		raw_desc->vin_id = vin;
		raw_desc->skip_cache_sync = 1;
		if(get_cap_size(fd_iav,&query_desc)<0)
			return -1;
		cap_size = raw_desc->pitch*raw_desc->height;
		img_raw_desc.width_in_byte = raw_desc->width_in_byte;
		img_raw_desc.height = raw_desc->height;
		img_raw_desc.pitch = raw_desc->pitch;
		snprintf(suffix, sizeof(suffix), "raw");
		printf("%s width %d height %d pitch %d\n", suffix,
			raw_desc->width_in_byte, raw_desc->height, raw_desc->pitch);
	}else if(yuv_cap_mode){
		query_desc.qid = IAV_DESC_CANVAS;
		query_desc.arg.canvas.canvas_id = 0;
		if(get_cap_size(fd_iav,&query_desc)<0)
			return -1;
		yuv_cap = &query_desc.arg.canvas.yuv;
		cap_size = yuv_cap->width*yuv_cap->height*3/2;
		snprintf(suffix, sizeof(suffix), "yuv");
		printf("%s width %d height %d pitch %d\n", suffix, yuv_cap->width, yuv_cap->height, yuv_cap->pitch);
	}else if(me1_cap_mode){
		query_desc.qid = IAV_DESC_CANVAS;
		query_desc.arg.canvas.canvas_id = 0;
		if(get_cap_size(fd_iav,&query_desc)<0)
			return -1;
		me1_cap = &query_desc.arg.canvas.me1;
		cap_size = me1_cap->width*me1_cap->height;
		snprintf(suffix, sizeof(suffix), "me1");
		printf("%s width %d height %d pitch %d\n", suffix, me1_cap->width, me1_cap->height, me1_cap->pitch);
	}
	printf("allocate mem for %d x %d\n", cap_size, cap_count);

	cap_buf = malloc(cap_size* cap_count);
	if(cap_buf == NULL) {
		printf("No enough memory.\n");
		return -1;
	}
	// memset(cap_buf, 0, cap_size*cap_count);
	for(i=0; i<cap_count; i++){
		memcpy(cap_buf + cap_size*i, cap_buf, cap_size);
	}

	if(raw_cap_mode || yuv_cap_mode || me1_cap_mode){
		wp = cap_buf;
		for(i=0; i<cap_count; i++){
			if(raw_cap_mode){
				save_raw2mem(fd_iav, wp, &last_frame_seq);
			}
			else if(yuv_cap_mode){
				save_yuv2mem(fd_iav, wp);
			}
			else if(me1_cap_mode){
				save_me12mem(fd_iav, wp);
			}
			wp += cap_size;
		}

		wp = cap_buf;
		for(i=0; i<cap_count; i++){
			save_2file(fd_iav, wp, cap_size, i, file_name, suffix, &img_raw_desc);
			wp += cap_size;
		}
	}

	free(cap_buf);
	return 0;
}


int main(int argc, char **argv)
{
	int fd_iav=-1;

	if(raw_init_param(argc, argv)<0 || argc<2){
		usage();
		return -1;
	}

	// -D option should work with the -r option
	if(direct_io && (!raw_cap_mode)){
		printf("Stopped! Direct_IO is only available for capturing raw image.\n");
		return -1;
	}

	if((fd_iav = open("/dev/iav", O_RDWR, 0)) < 0){
		perror("/dev/iav");
		return -1;
	}

	map_bsb(fd_iav);

	if(direct_io){
		run_in_direct_io_mode(fd_iav);
	}else{
		run_in_normal_cap_mode(fd_iav);
	}

	if(fd_iav >= 0){
		close(fd_iav);
	}
	if(dsp_mem){
		munmap(dsp_mem, dsp_size);
		dsp_mem = NULL;
	}

	return 0;
}
