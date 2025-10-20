/*******************************************************************************
 * test_aaa_service.c
 *
 * History:
 *    2019/08/23 - [Teng Huang] created file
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
#include <getopt.h>
#include <dlfcn.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <sched.h>
#include <signal.h>
#include <pthread.h>
#include <semaphore.h>
#include "iav_ioctl.h"
#include "img_flow_api.h"
#include "product_parse_lua.h"
#include "custom_img_flow_op.h"
#include "lib_eazydds.h"

#define SCANF_INT(addr)		do {	\
			if (scanf("%d", addr) <= 0) {	\
				printf("Input error, please enter an integer\n");	\
				return -1;					\
			}							\
		} while (0)

int fd_iav;
static u8 current_chan_id = 0;
//different pattern flags
static u8 interactive_enble =0;
static u8 display_enable=0;
static u8 display_loop_flag=1;
static u8 debug_enble =0;
static u8 calibration_enable = 0;
static u8 calibration_mode = 0;
static u8 channel_id = 0;
static u8 load_product_info_enable = 0;
static u8 load_calibration_raw_enable = 0;
static char product_file[512];
static char calibration_raw[512];
pthread_t thread_display_on_screen;
void display_thread_proc();
void destroy_display_thread();

static const char* short_options = "aisdlhc:p:I:D:N:r:";
static struct option long_options[] = {
	{"aaa",0,0,'a'},
	{"interactive",0,0,'i'},
	{"string_display_on_screen",0,0,'s'},//just for debug
	{"debug",0,0,'d'},
	{"low_ct",0,0,'l'},
	{"high_ct",0,0,'h'},
	{"calibration",1,0,'c'},
	{"product_cfg", 1, 0, 'p'},
	{"lens_mount_id", 1, 0, 'I'},
	{"lens_cali_mode", 1, 0, 'D'},
	{"channel_id", 1, 0, 'N'},
	{"calibration_input_raw", 1, 0, 'r'},
};
static color_setting_t color_setting = {
	{0, 0, 0, 0, 0, 0, 0, 0},
	{100, 100, 100, 100, 100, 100, 100, 100},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{100, 100, 100, 100, 100, 100, 100, 100},
	{127, 127,127},
};
static colors_t color_set = MASTER;

static int init_param(int argc, char **argv)
{
	int ch;
	int option_index = 0;

	opterr = 0;
	while ((ch = getopt_long(argc, argv, short_options, long_options, &option_index)) != -1) {
        switch (ch) {
        case 'a':
            break;
		case 'i':
			interactive_enble = 1;
			break;
		case 's'://only for debug
			display_enable = 1;
			break;
        case 'd':
            debug_enble = 1;
            break;
		case 'c':
			calibration_enable = 1;
			if(!calibration_mode)
				calibration_mode = atoi(optarg);
			break;
		case 'p':
			load_product_info_enable = 1;
			snprintf(product_file, IF_FILE_NAME_SIZE, "%s", optarg);
			product_file[IF_FILE_NAME_SIZE - 1] = '\0';
			break;
		case 'N':
			channel_id = atoi(optarg);
			break;
		case 'r':
			load_calibration_raw_enable = 1;
			snprintf(calibration_raw, IF_FILE_NAME_SIZE, "%s", optarg);
			calibration_raw[IF_FILE_NAME_SIZE - 1] = '\0';
			break;
		case 'l':
			calibration_mode = CALIB_VIGNET_LOW_CT;
			break;
		case 'h':
			calibration_mode = CALIB_VIGNET_HIGH_CT;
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
	{"-a","\tauto config"},
	{"-i","\tinteractive mode"},
	{"-p","\tload product config"},
	{"-s","\tstring display on screen"},
	{"-d","\tdebug IK for internal"},
	{"-c","\tcalibration mode"},
	{"-N","\tvin channel"},
	{"-r","\tcalibration input raw file"},
	{"-l","\tin the low color temperature state of vignette calibration"},
	{"-h","\tin the high color temperature state of vignette calibration"}
};
static void usage()
{
	int i;
	printf("test_aaa_service usage:\n");
	int cnt = sizeof(hint)/sizeof(hint[0]);

	for(i=0; i<cnt; i++) {
		printf("%s %s\n", hint[i].arg, hint[i].str);
	}
	printf("Examples:\n");
	printf("test_aaa_service -a\t:auto config\n");
	printf("test_aaa_service -i\t:interactive mode\n");
	printf("test_aaa_service -s\t:string display on screen\n");
	printf("test_aaa_service -p\t:load product config\n");
	printf("test_aaa_service -d\t:debug IK for internal\n");
	printf("test_aaa_service -c\t:calibration mode\n");
	printf("\n");
}

static void sigstop(int signo)
{
	signo = signo;
	display_enable=0;
	if(thread_display_on_screen!=0){
		if( pthread_join(thread_display_on_screen, NULL)!=0) {
			printf("pthread join fail\n");
		};
		thread_display_on_screen=0;
	}

	destroy_img_flow();
	close(fd_iav);
	exit(1);
}
static void show_work_vin(void)
{
	printf("Channel[%d]: ", current_chan_id);
}
static void show_work_color(void)
{
	printf("Active color channel is %d\n",color_set);
}
/****************************************************
 *	test_aaa_service -i settings
 ****************************************************/
 static int show_menu(void)
{
	printf("\n================================================\n");
	printf("  g -- global settings\n");
	printf("  i -- show aaa statistics information\n");
	printf("  e -- exposure control settings\n");
	printf("  w -- white balance settings\n");
	printf("  a -- image adjustment settings\n");
	printf("  n -- nn isp settings\n");
	printf("  d -- dynamic change channel vsrc mapping\n");
	printf("  q -- quit\n");
	printf("================================================\n");
	show_work_vin();
	printf("> ");
	return 0;
}
/****************************************************
 *	Global Settings
 ****************************************************/
static int show_global_setting_menu(void)
{
	printf("\n================ Global Settings ================\n");
	printf("  a -- get aaa algo lib version [Text Output]\n");
	printf("  v -- get img_flow lib version [Text Output]\n");
	printf("  j -- get adj parameter version [Text Output]\n");
	printf("  e -- get aeb parameter version [Text Output]\n");
	printf("  l -- set img_algo log level [Enumeration Input]\n");
	printf("  f -- set img_flow log level [Enumeration Input]\n");
	printf("  c -- set active vin channel id [Integer Input]\n");
	printf("  s -- AAA flow start or stop for all channels [Two State Input]\n");
	printf("  i -- show aaa config information [Text Output]\n");
	printf("  S -- save aaa config lua file [Text Output]\n");
	printf("  q -- Return to upper level\n");
	printf("================================================\n");
	show_work_vin();
	printf("G > ");

	return 0;
}
static int select_chan_id(void)
{
	int i;
	int chan_num;
	if(imgflow_get_flow_chan_num(&chan_num) < 0){
		printf("imgflow_get_flow_chan_num error!");
		return -1;
	}
	printf("\nSelect Vin index (range: 0~%d)\n> ",
		(chan_num <= CONFIG_AMBARELLA_MAX_CHANNEL_NUM) ? chan_num-1 : CONFIG_AMBARELLA_MAX_CHANNEL_NUM-1);
	SCANF_INT(&i);
	if((i >= chan_num) || (i >= CONFIG_AMBARELLA_MAX_CHANNEL_NUM)){
		printf("error: chan_id must be in [0~%d]\n",
			(chan_num <= CONFIG_AMBARELLA_MAX_CHANNEL_NUM) ? chan_num-1 : CONFIG_AMBARELLA_MAX_CHANNEL_NUM-1);
		return -1;
	}
	current_chan_id = i;

	return 0;
}
static int display_aaa_lib_version(void)
{
	img_lib_version_t p_img_algo_info;
	if(imgflow_algo_get_lib_version(&p_img_algo_info) < 0){
		printf("imgflow_algo_get_lib_version error!");
		return -1;
	}
	printf("\n[Algo lib info]:\n");
	printf("\tAlgo lib Version : %d \n\tLast updated time: %x\n",
		((p_img_algo_info.major << 16) | (p_img_algo_info.minor << 8) |(p_img_algo_info.patch)), p_img_algo_info.mod_time);

	return 0;
}
static int display_img_flow_lib_version(void)
{
	img_flow_version_t p_img_flow_version;
	if(imgflow_get_flow_version(&p_img_flow_version) < 0){
		printf("imgflow_get_flow_version error!");
		return -1;
	}
	printf("\n[Flow lib info]:\n");
	printf("\tFlow lib Version : %s-%d.%d.%d (Last updated: %x)\n",
		p_img_flow_version.description, p_img_flow_version.major,
		p_img_flow_version.minor, p_img_flow_version.patch,
		p_img_flow_version.mod_time);

	return 0;
}
static int display_adj_parameter_version(int chan_id)
{
	img_version_t p_adj_param_info;
	if(imgflow_get_adj_param_version(&p_adj_param_info, chan_id) < 0){
		printf("imgflow_get_adj_param_version error!");
		return -1;
	}
	printf("\n[%d][ADJ parameter version info]:\n", chan_id);
		printf("\tADJ parameter version : %lld \n\tLast updated date: %x\n\tLast updated time: %x\n",
			p_adj_param_info.version, p_adj_param_info.mod_date, p_adj_param_info.mod_time);

	return 0;
}
static int display_aeb_parameter_version(int chan_id)
{
	img_version_t p_aeb_param_info;
	if(imgflow_get_aeb_param_version(&p_aeb_param_info, chan_id) < 0){
		printf("imgflow_get_aeb_param_version error!");
		return -1;
	}
	printf("\n[%d][AEB parameter version info]:\n", chan_id);
	printf("\tAEB parameter version : %lld \n\tLast updated date: %x\n\tLast updated time: %x\n",
		p_aeb_param_info.version, p_aeb_param_info.mod_date, p_aeb_param_info.mod_time);

	return 0;
}
static int global_setting(int *aaa_running)
{
	int i, exit_flag, error_opt;
	char ch;

	show_global_setting_menu();
	ch = getchar();
	while(ch){
		exit_flag = 0;
		error_opt = 0;
		switch (ch) {
		case 'a':
			if(display_aaa_lib_version() < 0){
				printf("display_aaa_lib_version error!");
				return -1;
			}
			break;
		case 'v':
			if(display_img_flow_lib_version() < 0){
				printf("display_img_flow_lib_version error!");
				return -1;
			}
			break;
		case 'j':
			if(display_adj_parameter_version(current_chan_id) < 0){
				printf("display_adj_parameter_version error!");
				return -1;
			}
			break;
		case 'e':
			if(display_aeb_parameter_version(current_chan_id) < 0){
				printf("display_aeb_parameter_version error!");
				return -1;
			}
			break;
		case 'l':
			printf("\nInput log option: (ae=0x1, awb=0x2, af=0x4, parser=0x8, main=0x10, hdr=0x20, debug=0x40, group_aaa=0x80, sw_als=0x100)\n> ");
			SCANF_INT(&i);
			if(imgflow_set_algo_log_level(i) < 0){ //ae=0x1, awb=0x2, af=0x4, parser=0x8, main=0x10, hdr=0x20, debug=0x40, group_aaa=0x80, sw_als=0x100
				printf("imgflow_set_algo_log_level error!");
				return -1;
			}
			break;
		case 'f':
			printf("\nInput log level: (Error=0, Info=1, Debug=2)\n> ");
			SCANF_INT(&i);
			if(imgflow_set_flow_log_level(i) <0){
				printf("imgflow_set_flow_log_level error!");
				return -1;
			}
			break;
		case 'c':
			if(select_chan_id() < 0){
				printf("select_chan_id error!");
				return -1;
			}
			break;
		case 's':// control aaa flow start or stop for all channels
			printf("\nAAA flow is %srunning.\n", *aaa_running ? "" : "not ");
			printf("0 - Stop AAA flow, 1 - Start AAA flow\n> ");
			SCANF_INT(&i);
			if(i == 0){
				if(*aaa_running == 1){
					destroy_display_thread();
					if(destroy_img_flow() < 0){
						printf("destroy_img_flow error!\n");
						return -1;
					}
					*aaa_running = 0;
				}
			}else if (i == 1){
				if(*aaa_running == 0){
					create_img_flow(fd_iav);
					*aaa_running = 1;
				}
				if(display_enable){
					display_loop_flag = 1;
					if((pthread_create(&thread_display_on_screen, NULL, (void*)display_thread_proc,NULL) != 0)){
						printf("create a new thread fail!\n");
					}
				}
			}else{
				printf("Invalid input for this option!\n");
			}
			break;
		case 'i':
			if(imgflow_dump_algo_config(NULL, 0) < 0){
				printf("imgflow_dump_algo_config error!\n");
				return -1;
			}
			break;
		case 'S':
			if(imgflow_save_lua_file(LUA_FILE_PATH) < 0){
				printf("imgflow_save_lua_file error!\n");
				return -1;
			}
			printf("successfully saved iq_aaa_config.lua, the path is %s\n", LUA_FILE_PATH);
			break;
		case 'q':
			exit_flag = 1;
			break;
		default:
			error_opt = 1;
			break;
		}
		if(exit_flag)
			break;
		if(error_opt == 0){
			show_global_setting_menu();
		}
		ch = getchar();
	}

	return 0;
}
/****************************************************
 *	Show Statistics Settings
 ****************************************************/
static int show_statistics_menu(void)
{
	printf("\n================ Statistics Data ================\n");
	printf("  b -- Get AWB statistics data[Text Output]\n");
	printf("  e -- Get AE statistics data[Text Output]\n");
	printf("  f -- Get AF statistics data[Text Output]\n");
	printf("  t -- Get channel statistics data time[Text Output]\n");
	printf("  q -- Return to upper level\n");
	printf("================================================\n");
	show_work_vin();
	printf("S > ");
	return 0;
}
static int statistics_data_setting(void)
{
	int exit_flag, error_opt;
	char ch, userInput;
	int i, stdinFlags;
	u8 change_AE_target_enable = 0, change_AWB_gain_enable = 0;
	//printf("***statistics_data_setting : start***");
	show_statistics_menu();
	ch = getchar();
	while (ch) {
		exit_flag = 0;
		error_opt = 0;
		switch (ch) {
		case 'b':
			/*printf("\nInput Get AWB Statistics Times (1 ~ 1000):\n> ");
			SCANF_INT(&i);
			if(i>1000 || i<1){
				printf("Get Times Out of Range!\n");
				break;
			}else{
				imgflow_get_statistics_data(current_chan_id,i,STATIS_AWB);
			}*/

			printf("Press 'q/Q' to quit. Press 's/S' to start changing the target ratio.\n");
			stdinFlags = fcntl(STDIN_FILENO, F_GETFL, 0); // Get current flags for stdin
    		fcntl(STDIN_FILENO, F_SETFL, stdinFlags | O_NONBLOCK); // Set non-blocking mode

			while(1){
				userInput = getchar();
				if (userInput == 'q' || userInput == 'Q') {
            		printf("Exit signal received. Terminating program...\n");
            		break;
        		}
				if (userInput == 's' || userInput == 'S') {
					printf("Enable changing the gain...\n");
					change_AWB_gain_enable = 1;
					userInput = '0';
				}

				imgflow_get_AWB_statistics_data(current_chan_id, change_AWB_gain_enable);
				if(change_AWB_gain_enable){change_AWB_gain_enable = 0;}
				
				usleep(2000*1000);				
			}
			// restore stdin to blocking mode
    		fcntl(STDIN_FILENO, F_SETFL, stdinFlags);

			break;
		case 'e':
			/*printf("\nInput Get AE Statistics Times (1 ~ 1000):\n> ");
			SCANF_INT(&i);
			if(i>1000 || i<1){
				printf("Get Times Out of Range!\n");
				break;
			}else{
				//printf("***statistics_data_setting : AE start***");
				imgflow_get_statistics_data(current_chan_id,i,STATIS_AE);
				//printf("***statistics_data_setting : AE end***");
			}*/

    		printf("Press 'q/Q' to quit. Press 's/S' to start changing the target ratio.\n");
			stdinFlags = fcntl(STDIN_FILENO, F_GETFL, 0); // Get current flags for stdin
    		fcntl(STDIN_FILENO, F_SETFL, stdinFlags | O_NONBLOCK); // Set non-blocking mode

			while(1){
				userInput = getchar();
				if (userInput == 'q' || userInput == 'Q') {
            		printf("Exit signal received. Terminating program...\n");
            		break;
        		}
				if (userInput == 's' || userInput == 'S') {
					printf("Enable changing the target ratio...\n");
					change_AE_target_enable = 1;
				}

				imgflow_get_AE_statistics_data(current_chan_id, change_AE_target_enable);
				
				usleep(2000*1000);				
			}
			// restore stdin to blocking mode
    		fcntl(STDIN_FILENO, F_SETFL, stdinFlags);

			break;
		case 'f':
			printf("\nInput Get AF Statistics Times (1 ~ 1000) :\n> ");
			SCANF_INT(&i);
			if(i>1000 || i<1){
				printf("Get Times Out of Range!\n");
				break;
			}else{
				imgflow_get_statistics_data(current_chan_id,i,STATIS_AF);
			}
			break;
		case 't':
			printf("\nInput Get timing Times (1 ~ 1000) :\n> ");
			SCANF_INT(&i);
			if(i>1000 || i<1){
				printf("Get Times Out of Range!\n");
				break;
			}else{
				imgflow_get_channel_statistics_data_time(current_chan_id, i);
			}
			break;
		case 'q':
			exit_flag = 1;
			break;
		default:
			error_opt = 1;
			break;
		}
		if (exit_flag)
			break;
		if (error_opt == 0) {
			show_statistics_menu();
		}
		ch = getchar();
	}
	//printf("***statistics_data_setting : end***");
	return 0;
}
/****************************************************
 *	Auto-exposure Settings
 ****************************************************/
 static int show_exposure_setting_menu(void)
{
	printf("\n================ Exposure Control Settings ================\n");
	printf("  E -- AE start and stop [Two State Input]\n");
	printf("  e -- set ae target ratio [Integer Input]\n");
	printf("  j -- set ae target adjustment range [Integer Input]\n");
	printf("  r -- get current shutter time and sensor gain [Text Output]\n");
	printf("  y -- get current luma value [Text Output]\n");
	printf("  G -- set sensor gain [Integer Input]\n");
	printf("  s -- set shutter time [Integer Input]\n");
	printf("  m -- set metering config [Double Enumeration Input]\n");
	printf("  S -- set speed level [Integer Input]\n");
	printf("  k -- set auto knee [Integer Input]\n");
	printf("  l -- get ae lines [Text Output]\n");
	printf("  t -- set shutter time min [Integer Input]\n");
	printf("  T -- set shutter time max [Integer Input]\n");
	printf("  M -- set sensor gain max [Integer Input]\n");
	printf("  g -- set sensor gain min [Integer Input]\n");
	printf("  a -- set anti-flicker mode [Enumeration Input]\n");
	printf("  R -- set slow shutter enable and disable [Two State Input]\n");
	printf("  q -- Return to upper level\n");
	printf("================================================\n");
	show_work_vin();
	printf("E > ");

	return 0;
}
static int exposure_setting(int *ae_running)
{
	ae_running = ae_running;
	int i, exit_flag, error_opt;
	char ch;
	int value;
	u16 rgb_luma;
	u16 cfa_luma;
	u8 speed_level, auto_knee;
	ae_meter_config_t img_config;
	int shutter[MAX_EXPOSURE_NUM], sensor_gain[MAX_EXPOSURE_NUM], hdr_expo_num;

	img_config_info_t img_cfg[CONFIG_AMBARELLA_MAX_CHANNEL_NUM] = {0};
	img_gen_ae_line_param ae_line_param = {0};
	img_gen_ae_line_param current_ae_line_param={0};
	int shutter_time_min;
	int shutter_time_max;
	int sensor_gain_min;
	int sensor_gain_max;
	int ae_status=0;

	u8 custom_ae_metering_table1[MAX_AE_TILE_NUM] = {	//Left half window as ROI
			1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
	};
	u8 custom_ae_metering_table2[MAX_AE_TILE_NUM] = {	//Right half window as ROI
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
	};
	int line_num=3, line_belt=2;
	line_t LINES_50HZ[] = {
		{{{SHUTTER_1BY100, ISO_100, 0}}, {{SHUTTER_1BY100, ISO_300,0}}},
		{{{SHUTTER_1BY50, ISO_100, 0}}, {{SHUTTER_1BY50, ISO_300,0}}},
		{{{SHUTTER_1BY25, ISO_100, 0}}, {{SHUTTER_1BY25, ISO_400,0}}},
	};

	line_t LINES_60HZ[] = {
		{{{SHUTTER_1BY120, ISO_100, 0}}, {{SHUTTER_1BY120, ISO_300,0}}},
		{{{SHUTTER_1BY60, ISO_100, 0}}, {{SHUTTER_1BY60, ISO_300,0}}},
		{{{SHUTTER_1BY30, ISO_100, 0}}, {{SHUTTER_1BY30, ISO_400,0}}},
	};

	show_exposure_setting_menu();
	ch = getchar();
	while(ch){
		exit_flag = 0;
		error_opt = 0;
		switch(ch){
		case 'E':
			if(imgflow_get_ae_status(&ae_status, current_chan_id)<0){
				printf("imgflow_get_ae_status error!\n");
				return -1;
			}
			printf("\nAe function is %srunning.\n",ae_status ? "" : "not ");
			printf("0 - Stop Ae function, 1 - Start Ae function\n>");
			SCANF_INT(&i);
			if(imgflow_set_ae_status(!!i, current_chan_id) < 0){
				printf("imgflow_set_ae_status error!\n");
				return -1;
			}
			if(!!i>0){
				printf("The ae function has enabled.\n");
			}else{
				printf("The ae function has been disabled.\n");
			}
			break;
		case 'e':
			if(imgflow_get_ae_target_ratio(&value, current_chan_id)){
				printf("imgflow_get_ae_target_ratio error!\n");
				return -1;
			}
			printf("\nCurrent ae target ratio[256,4096]: %d \n", value);
			printf("Input new ae target ratio[256,4096]: \n> ");
			SCANF_INT(&value);
			if (imgflow_set_ae_target_ratio(value, current_chan_id) < 0) {
				printf("imgflow_set_ae_target_ratio error!\n");
				return -1;
			}
			break;
		case 'j':
			if(imgflow_get_ae_target_adj(&value, current_chan_id)){
				printf("imgflow_get_ae_target_adj error!\n");
				return -1;
			}
			printf("\nCurrent ae_target_adj[0,31]: %d \n", value);
			printf("Input new ae_target_adj[0,31]: \n> ");
			SCANF_INT(&value);
			if (imgflow_set_ae_target_adj(value, current_chan_id) < 0) {
				printf("imgflow_set_ae_target_adj error!\n");
				return -1;
			}
			break;
		case 'r':
			if(imgflow_get_sensor_shutter_time(shutter, current_chan_id) < 0){
				printf("imgflow_get_hdr_sensor_shutter_group error!\n");
				return -1;
			}
			if(get_img_config(img_cfg)<0){
				printf("get_img_config error!\n");
				return -1;
			}
			hdr_expo_num = img_cfg[current_chan_id].expo_num;
			printf("\n=== %s shutter time: ===\n",(hdr_expo_num > 1) ? "HDR" : "Linear");
			for (i = 0; i < hdr_expo_num; i++) {
				printf(" Id[%d]\t 1/%d sec\n", i, DIV_ROUND(512000000, shutter[i]));
			}
			if(imgflow_get_sensor_agc(sensor_gain, current_chan_id) < 0){
				printf("imgflow_get_sensor_agc error!\n");
				return -1;
			}
			printf("=== %s sensor gain: ===\n",(hdr_expo_num > 1) ? "HDR" : "Linear");
			for (i = 0; i < hdr_expo_num; i++) {
				printf(" Id[%d]\t %d dB\n", i, (sensor_gain[i] >> 24));
			}
			break;
		case 'G'://set sensor gain
			printf("\nBefore setting sensor gain, ae function needs to be disabled\n");
			if(imgflow_set_ae_status(0, current_chan_id)<0){
				printf("imgflow_set_ae_status error!\n");
				return -1;
			}
			printf("The ae function has been disabled\n");
			if(imgflow_get_sensor_agc(sensor_gain, current_chan_id) < 0){
				printf("imgflow_get_sensor_agc error!\n");
				return -1;
			}
			if(get_img_config(img_cfg) < 0){
				printf("get_img_config error!\n");
				return -1;
			}
			hdr_expo_num = img_cfg[current_chan_id].expo_num;
			printf("=== %s sensor gain: ===\n",(hdr_expo_num > 1) ? "HDR" : "Linear");
			for(i = 0; i < hdr_expo_num; i++){
				printf(" Id[%d]\t %d dB\n", i, (sensor_gain[i] >> 24));
			}
			if(hdr_expo_num > 1){
				printf("\nInput the frame Id of the new AGC [0~%d]:\n> ", hdr_expo_num - 1);
				SCANF_INT(&i);
				if(i >= hdr_expo_num){
					printf("Error!The value must be [0~%d]\n", hdr_expo_num - 1);
					break;
				}
				printf("Input new AGC for frame Id[%d]\n> ", i);
				SCANF_INT(&sensor_gain[i]);
				sensor_gain[i] = sensor_gain[i] << 24;
				if(imgflow_set_sensor_agc(sensor_gain, current_chan_id) < 0){
					printf("imgflow_set_sensor_agc error!\n");
					return -1;
				}
			}else{
				printf("Input new sensor gain in dB: (range 0 ~ 36)\n> ");
				SCANF_INT(&sensor_gain[0]);
				sensor_gain[0] = sensor_gain[0] << 24;
				if(imgflow_set_sensor_agc(&sensor_gain[0], current_chan_id) < 0){
					printf("imgflow_set_sensor_agc error!\n");
					return -1;
				}
			}
			break;
		case 's'://set manual shutter time
			printf("\nBefore setting shutter time, ae function needs to be disabled\n");
			if(imgflow_set_ae_status(0, current_chan_id) < 0){
				printf("imgflow_set_ae_status error!\n");
				return -1;
			}
			printf("The ae function has been disabled\n");
			if(imgflow_get_sensor_shutter_time(shutter, current_chan_id) < 0){
				printf("imgflow_get_hdr_sensor_shutter_group error!\n");
				return -1;
			}
			if(get_img_config(img_cfg)<0){
				printf("get_img_config error!\n");
				return -1;
			}
			hdr_expo_num = img_cfg[current_chan_id].expo_num;
			printf("=== %s shutter time: ===\n",(hdr_expo_num > 1) ? "HDR" : "Linear");
			for (i = 0; i < hdr_expo_num; i++) {
				printf(" Id[%d]\t 1/%d sec\n", i, DIV_ROUND(512000000, shutter[i]));
			}

			if(imgflow_get_sensor_shutter_min(&shutter_time_min, current_chan_id)<0){
				printf("imgflow_get_sensor_shutter_min error\n");
				return -1;
			}
			if(imgflow_get_sensor_shutter_max(&shutter_time_max, current_chan_id) < 0){
				printf("imgflow_get_sensor_shutter_max error\n");
				return -1;
			}
			if(hdr_expo_num > 1){
				printf("\nInput the frame Id of the new shutter [0~%d]:\n> ", hdr_expo_num - 1);
				SCANF_INT(&i);
				if(i >= hdr_expo_num){
					printf("Error!The value must be [0~%d]\n", hdr_expo_num - 1);
					break;
				}
				printf("Input new shutter in 1/sec for frame Id[%d][%d,%d]\n> ", i, shutter_time_max, shutter_time_min);
				SCANF_INT(&shutter[i]);
				shutter[i] = DIV_ROUND(512000000, shutter[i]);
			}else{
				printf("Input new shutter in 1/sec[%d,%d]: \n> ", shutter_time_max, shutter_time_min);
				SCANF_INT(&shutter[0]);
				shutter[0] = DIV_ROUND(512000000, shutter[0]);
			}
			if(imgflow_set_sensor_shutter_time(shutter, current_chan_id) < 0){
				printf("imgflow_set_hdr_sensor_shutter_group error!\n");
				return -1;
			}
			break;
		case 'm':
			if(imgflow_get_ae_meter_config(&img_config, current_chan_id)){
				printf("imgflow_get_ae_meter_config error!\n");
				return -1;
			}
			printf("\n0-Spot Metering\n");
			printf("1-Center Metering\n");
			printf("2-Average Metering\n");
			printf("3-Custom Metering\n");
			printf("4-histgram rgb Metering\n");
			printf("5-histgram Metering\n");
			printf("Current ae metering mode is %d\n", img_config.mode);
			printf("Input new ae metering mode[0-%d]:\n> ", (AE_METERING_TYPE_NUMBER-1));
			SCANF_INT((int *)&img_config.mode);
			if(imgflow_set_ae_meter_config(&img_config, current_chan_id)){
				printf("imgflow_set_ae_meter_config error!\n");
				return -1;
			}
			if (img_config.mode != AE_CUSTOM_METERING)
				break;
			// when mode is AE_CUSTOM_METERING
			printf("\n0-left half window\n");
			printf("1-right half window\n");
			printf("Please choose the AE window:\n");
			SCANF_INT(&i);
			if(i == 0){
				memcpy(img_config.meter_roi, custom_ae_metering_table1, sizeof(custom_ae_metering_table1));
			}
			else if(i == 1){
				memcpy(img_config.meter_roi, custom_ae_metering_table2, sizeof(custom_ae_metering_table1));
			}else{
				printf("imgflow_set_ae_metering_table error[%d]. 0-left half window, 1-right half window\n", i);
				break;
			}
			if(imgflow_set_ae_meter_config(&img_config, current_chan_id) < 0){
				printf("imgflow_set_ae_meter_config error!\n");
				return -1;
			}
			break;
		case 'y'://get luma value
			if(imgflow_get_cfa_luma(&cfa_luma, current_chan_id)){
				printf("imgflow_get_cfa_luma error!\n");
				return -1;
			}
			if(imgflow_get_rgb_luma(&rgb_luma, current_chan_id)){
				printf("imgflow_get_rgb_luma error!\n");
				return -1;
			}
			printf("\nCurrent rgb_luma_value = %d, cfa_luma_value = %d\n", rgb_luma, cfa_luma);
			break;
		case 'S':
			imgflow_get_ae_speed(&speed_level, current_chan_id);
			printf("\nCurrent ae speed level[range:0 ~ 8,8 is the fastest]: %d \n", speed_level);
			printf("Input new ae speed level[range:0 ~ 8,8 is the fastest]: \n> ");
			SCANF_INT(&i);
			if(i < IF_AE_SPEED_LEVEL_MIN || i > IF_AE_SPEED_LEVEL_MAX){
				printf("input error! the valid range of ae speed level is [%d ~ %d]\n",
					IF_AE_SPEED_LEVEL_MIN, IF_AE_SPEED_LEVEL_MAX);
				return -1;
			}
			speed_level = i;
			if(imgflow_set_ae_speed(speed_level, current_chan_id) < 0){
				printf("imgflow_set_ae_speed error!\n");
				return -1;
			}
			break;
		case 'k':
			imgflow_get_ae_auto_knee(&auto_knee, current_chan_id);
			printf("\nCurrent ae auto_knee[range:%d ~ %d]: %d \n",
				IF_AE_AUTO_KNEE_MIN, IF_AE_AUTO_KNEE_MAX, auto_knee);
			printf("Input new ae auto_knee[range:%d ~ %d]: \n> ",
				IF_AE_AUTO_KNEE_MIN, IF_AE_AUTO_KNEE_MAX);
			SCANF_INT(&i);
			if(i < IF_AE_AUTO_KNEE_MIN || i > IF_AE_AUTO_KNEE_MAX){
				printf("input error! the valid range of auto_knee is [%d ~ %d]\n",
					IF_AE_AUTO_KNEE_MIN, IF_AE_AUTO_KNEE_MAX);
				return -1;
			}
			auto_knee = i;
			if(imgflow_set_ae_auto_knee(auto_knee, current_chan_id) < 0){
				printf("imgflow_set_ae_auto_knee error!\n");
				return -1;
			}
			break;
		case 'l'://get ae lines
			if(imgflow_get_ae_line_config(&current_ae_line_param, current_chan_id)<0){
				printf("imgflow_get_ae_line_config error\n");
				return -1;
			}
			break;
		case 't'://set shutter min
			if(imgflow_get_sensor_shutter_min(&shutter_time_min, current_chan_id)<0){
				printf("imgflow_get_sensor_shutter_min error\n");
				return -1;
			}
			if(imgflow_get_sensor_shutter_max(&shutter_time_max, current_chan_id) < 0){
				printf("imgflow_get_sensor_shutter_max error\n");
				return -1;
			}
			printf("Current shutter time min is 1/%d sec\n", shutter_time_min);
			printf("Input new shutter time min in 1/n sec fomat[%d,%d]? (Ex, 120, 200, 400 ...)\n> ", shutter_time_max, shutter_time_min);
			SCANF_INT(&i);
			if(imgflow_set_sensor_shutter_min(i, current_chan_id) < 0){
				printf("imgflow_set_sensor_shutter_min error\n");
				return -1;
			}
			break;
		case 'T'://set shutter max
			if(imgflow_get_sensor_shutter_min(&shutter_time_min, current_chan_id)<0){
				printf("imgflow_get_sensor_shutter_min error\n");
				return -1;
			}
			if(imgflow_get_sensor_shutter_max(&shutter_time_max, current_chan_id) < 0){
				printf("imgflow_get_sensor_shutter_max error\n");
				return -1;
			}
			printf("Current shutter time max is 1/%d sec\n", shutter_time_max);
			printf("Input new shutter time max in 1/n sec fomat[%d,%d]? (Ex, 120, 200, 400 ...)\n> ", shutter_time_max, shutter_time_min);
			SCANF_INT(&i);
			if(imgflow_set_sensor_shutter_max(i, current_chan_id) < 0){
				printf("imgflow_set_sensor_shutter_max error\n");
				return -1;
			}
			break;
		case 'M'://set sensor gain max
			if(imgflow_get_sensor_agc_min(&sensor_gain_min, current_chan_id) < 0){
				printf("imgflow_get_sensor_agc_min error\n");
				return -1;
			}
			if(imgflow_get_sensor_agc_max(&sensor_gain_max, current_chan_id) < 0){
				printf("imgflow_get_sensor_agc_max error\n");
				return -1;
			}
			printf("Current sensor gain max is %d dB\n", sensor_gain_max);
			printf("Input new sensor gain max in dB[%d,%d]? (Ex, 24, 36, 48 ...)\n> ", sensor_gain_min, sensor_gain_max);
			SCANF_INT(&i);
			if(imgflow_set_sensor_agc_max(i, current_chan_id) < 0){
				printf("imgflow_set_sensor_agc_max error\n");
				return -1;
			}
			break;
		case 'g'://set sensor gain min
			if(imgflow_get_sensor_agc_min(&sensor_gain_min, current_chan_id) < 0){
				printf("imgflow_get_sensor_agc_min error\n");
				return -1;
			}
			if(imgflow_get_sensor_agc_max(&sensor_gain_max, current_chan_id) < 0){
				printf("imgflow_get_sensor_agc_max error\n");
				return -1;
			}
			printf("Current sensor gain min is %d dB\n", sensor_gain_min);
			printf("Input new sensor gain min in dB[%d,%d]? (Ex, 24, 36, 48 ...)\n> ", sensor_gain_min, sensor_gain_max);
			SCANF_INT(&i);
			if(imgflow_set_sensor_agc_min(i, current_chan_id) < 0){
				printf("imgflow_set_sensor_agc_min error\n");
				return -1;
			}
			break;
		case 'a'://anti-flicker
			if(imgflow_get_ae_line_config(&current_ae_line_param, current_chan_id) < 0){
				printf("imgflow_get_ae_line_from_aeb_config error\n");
				return -1;
			}
			if(current_ae_line_param.slow_shutter_enable){
				printf("set anti-flicker only when slow_shutter is disabled.\n");
				break;
			}
			if(imgflow_get_ae_line_from_aeb_config(&ae_line_param, current_chan_id) < 0){
				printf("imgflow_get_ae_line_config error\n");
				return -1;
			}
			printf("Anti-flicker mode? 0 - 50Hz  1 - 60Hz  2 - no-anti-flicker\n> ");
			SCANF_INT(&i);
			if(i == 0){
				memcpy(current_ae_line_param.ae_lines.ae_line_info[0].lines, LINES_50HZ, sizeof(LINES_50HZ));
				current_ae_line_param.anti_flicker_mode = 0;
			}else if(i == 1){
				memcpy(current_ae_line_param.ae_lines.ae_line_info[0].lines, LINES_60HZ, sizeof(LINES_60HZ));
				current_ae_line_param.anti_flicker_mode = 1;
			}else if(i == 2){
				current_ae_line_param.anti_flicker_mode = 2;
				if(imgflow_set_ae_line_config(&ae_line_param, current_chan_id)<0){
					printf("imgflow_set_ae_line_config error\n");
					return -1;
				}
				break;
			}else{
				printf("the valid options of anti_flicker is 0, 1, 2.\n");
				break;
			}
			current_ae_line_param.ae_lines.ae_line_info[0].line_num = line_num;
			current_ae_line_param.ae_lines.ae_line_info[0].line_belt = line_belt;
			current_ae_line_param.shutter_time_max = current_ae_line_param.ae_lines.ae_line_info[0].lines[line_num-1].end.factor[0];
			current_ae_line_param.shutter_time_min = current_ae_line_param.ae_lines.ae_line_info[0].lines[0].start.factor[0];
			current_ae_line_param.sensor_gain_max= current_ae_line_param.ae_lines.ae_line_info[0].lines[line_num-1].end.factor[1];
			current_ae_line_param.sensor_gain_min= current_ae_line_param.ae_lines.ae_line_info[0].lines[1].start.factor[1];
			if(imgflow_set_ae_line_config(&current_ae_line_param, current_chan_id)<0){
				printf("imgflow_set_ae_line_config error\n");
				return -1;
			}
			break;
		case 'R'://slow shutter
			if(imgflow_get_ae_line_from_aeb_config(&ae_line_param, current_chan_id) < 0){
				printf("imgflow_get_ae_line_config error\n");
				return -1;
			}
			if(imgflow_get_ae_line_config(&current_ae_line_param, current_chan_id) < 0){
				printf("imgflow_get_ae_line_from_aeb_config error\n");
				return -1;
			}
			printf("Current slow shutter mode is %s.\n",
				current_ae_line_param.slow_shutter_enable ? "enabled" : "disabled");
			printf("Input slow shutter mode? (0 - disable, 1 - enable)\n> ");
			SCANF_INT(&i);
			ae_line_param.slow_shutter_enable = !!i;
			if(imgflow_set_ae_line_config(&ae_line_param, current_chan_id) < 0){
				printf("imgflow_set_ae_line_config error\n");
				return -1;
			}
			break;
		case 'q':
			exit_flag = 1;
			break;
		default:
			error_opt = 1;
			break;
		}
		if(exit_flag)
			break;
		if(error_opt == 0){
			show_exposure_setting_menu();
		}
		ch = getchar();
	}

	return 0;
}
/****************************************************
 *	White Balance Settings
 ****************************************************/
static int show_white_balance_menu(void)
{
	printf("\n================ White Balance Settings ================\n");
	printf("  w -- AWB start or stop [Two State Input]\n");
	printf("  e -- set AWB method [Enumeration Input]\n");
	printf("  o -- set AWB mode (Need on normal method) [Enumeration Input]\n");
	printf("  v -- set AWB environment (Need on normal method and auto mode) [Enumeration Input]\n");
	printf("  f -- set AWB failure_remedy [Enumeration Input]\n");
	printf("  c -- set RGB gain for custom mode [Interactive Input]\n");
	printf("  s -- set AWB speed [Integer Input]\n");
	printf("  q -- Return to upper level\n");
	printf("================================================\n");
	show_work_vin();
	printf("W > ");

	return 0;
}
static int show_color_edit_menu(void)//RT
{
	printf("\n================ Color Edit Configurations ================\n");
	printf("  e -- color edit enable [Integer Input]\n");
	printf("  s -- set saturation_mul [Integer Input]\n");
	printf("  h -- set hue_shift [Integer Input]\n");
	printf("  v -- set value_mul [Integer Input]\n");
	printf("  c -- custom_rgb[3] (Need on custom mode)[Integer Input]\n");
	printf("  d -- color edit disable [Integer Input]\n");
	printf("  q -- Return to upper level\n");
	printf("================================================\n");
	show_work_color();
	show_work_vin();
	printf("a > ");

	return 0;
}
static int color_edit_setting(void)
{
	char ch;
	int i, exit_flag, error_opt;
	show_color_edit_menu();
	ch = getchar();
	while(ch){
		exit_flag = 0;
		error_opt = 0;
		switch(ch){
		case 'e':
			printf("\n0-Master [%d]\n",color_setting.enable[0]);
			printf("1-Red [%d]\n",color_setting.enable[1]);
			printf("2-Yellow [%d]\n",color_setting.enable[2]);
			printf("3-Green [%d]\n",color_setting.enable[3]);
			printf("4-Cyan [%d]\n",color_setting.enable[4]);
			printf("5-Blue [%d]\n",color_setting.enable[5]);
			printf("6-Magentas [%d]\n",color_setting.enable[6]);
			printf("7-Custom [%d]\n",color_setting.enable[7]);
			printf("Change and enable color channel\n>");
			SCANF_INT(&i);
			if(i >= COLOR_NUM){
				printf("Error! Please input 0 ~ 7\n");
				return -1;
			}else{
				color_set = i;
				color_setting.enable[color_set] = 1;
			}
			imgflow_set_color_setting(color_setting,current_chan_id);
			break;
		case 's':
			printf("Current active color channel is %d\n",color_set);
			printf("Current saturation mul = %d\n",color_setting.saturation_mul[color_set]);
			printf("Input new saturation mul in range 0~200 (unit 100)\n>");
			SCANF_INT(&i);
			if(i < 0 || i > 200){
				printf("Error! Please input 0~200\n");
			}else{
				color_setting.saturation_mul[color_set] = i;
			}
			imgflow_set_color_setting(color_setting,current_chan_id);
			break;
		case 'h':
			printf("Current active color channel is %d\n",color_set);
			printf("Current hue shift = %d\n",color_setting.hue_shift[color_set]);
			printf("Input new hue shift in range -60~60 (default 0)\n>");
			SCANF_INT(&i);
			if(i < -60 || i > 60){
				printf("Error! Please input -60~60\n");
			}else{
				color_setting.hue_shift[color_set] = i;
			}
			imgflow_set_color_setting(color_setting,current_chan_id);
			break;
		case 'v':
			printf("Current active color channel is %d\n",color_set);
			printf("Current value mul = %d\n",color_setting.value_mul[color_set]);
			printf("Input new value mul in range 0~200 (unit 100)\n>");
			SCANF_INT(&i);
			if(i < 0 || i > 200){
				printf("Error! Please input 0~200\n");
			}else{
				color_setting.value_mul[color_set] = i;
			}
			imgflow_set_color_setting(color_setting,current_chan_id);
			break;
		case 'c':
			printf("Current active color channel is %d\n",color_set);
			printf("Current R G B value:\n");
			printf("Red[%d]\n",color_setting.custom_rgb[0]);
			printf("Green[%d]\n",color_setting.custom_rgb[1]);
			printf("Blue[%d]\n",color_setting.custom_rgb[2]);
			printf("\n Input the color Id of R/G/B [0/1/2]\n > ");
			SCANF_INT(&i);
			if(i < 0 || i > 3){
				printf("Error! Please input 0~2\n");
				break;
			}
			printf("Input new value of %s \n > ", (i==0)?"Red":((i==1)?"Green":"Blue"));
			SCANF_INT(&color_setting.custom_rgb[i]);
			imgflow_set_color_setting(color_setting,current_chan_id);
			break;
		case 'd' :
			printf("\n0-Master [%d]\n",color_setting.enable[0]);
			printf("1-Red [%d]\n",color_setting.enable[1]);
			printf("2-Yellow [%d]\n",color_setting.enable[2]);
			printf("3-Green [%d]\n",color_setting.enable[3]);
			printf("4-Cyan [%d]\n",color_setting.enable[4]);
			printf("5-Blue [%d]\n",color_setting.enable[5]);
			printf("6-Magentas [%d]\n",color_setting.enable[6]);
			printf("7-Custom [%d]\n",color_setting.enable[7]);
			printf("Disable color channel\n>");
			SCANF_INT(&i);
			if(i >= COLOR_NUM){
				printf("Error! Please input 0 ~ 7\n");
				break;
			}else{
				color_setting.enable[i] = 0;
				color_setting.saturation_mul[i] = 100;
				color_setting.hue_shift[i] = 0;
				color_setting.value_mul[i] = 100;
				if(i == (int)color_set){
					printf("Warning! Current color channel disable, switch to master channel!\n");
					color_set = 0;
				}
			}
			imgflow_set_color_setting(color_setting,current_chan_id);
			break;
		case 'q':
			exit_flag = 1;
			break;
		default:
			error_opt = 1;
			break;
		}
		if(exit_flag)
			break;
		if(error_opt == 0){
			show_color_edit_menu();
		}
		ch = getchar();
	}

	return 0;
}
static int white_balance_setting(int *awb_running)
{
	awb_running = awb_running;
	int i, exit_flag, error_opt;
	char ch;

	awb_work_method_t wb_method;
	awb_control_mode_t wb_mode;
	awb_environment_t wb_environment;
	awb_failure_remedy_t wb_failure_remedy;
	wb_gain_t wb_gain;
	int awb_status=0;
	aaa_output_t aaa_output = {0};

	show_white_balance_menu();
	ch = getchar();
	while(ch){
		exit_flag = 0;
		error_opt = 0;
		switch(ch){
		case 'w':
			if(imgflow_get_awb_status(&awb_status, current_chan_id)<0){
				printf("imgflow_get_awb_status error!\n");
				return -1;
			}
			printf("\nAwb function is %srunning.\n", awb_status ? "" : "not ");
			printf("0 - Stop Awb function, 1 - Start Awb function\n>");
			SCANF_INT(&i);
			if(imgflow_set_awb_status(!!i, current_chan_id)<0){
				printf("imgflow_set_awb_status error!\n");
				return -1;
			}
			if(!!i>0){
				printf("The awb function has enabled.\n");
			}else{
				printf("The awb function has been disabled.\n");
			}
			break;
		case 'e':
			if(imgflow_get_awb_method(&wb_method, current_chan_id) <0 ){
				printf("imgflow_get_awb_method error!\n");
				return -1;
			}
			printf("\n0-normal method\n");
			printf("1-manual method\n");
			printf("2-grey world method\n");
			printf("Current AWB method is [%d].\n", wb_method);
			printf("Choose a new AWB method\n> ");
			SCANF_INT(&i);
			if(imgflow_set_awb_method(i, current_chan_id) < 0){
				printf("imgflow_set_awb_method error!\n");
				return -1;
			}
			break;
		case 'o':
			if(imgflow_get_awb_mode(&wb_mode, current_chan_id) < 0){
				printf("imgflow_get_awb_mode error!\n");
				return -1;
			}
			if(imgflow_get_aaa_output(&aaa_output, current_chan_id) < 0){
				printf("imgflow_get_aaa_output error\n");
				return -1;
			}
			printf("\nCurrent r_gain=%d,g_gain=%d,b_gain=%d\n", aaa_output.awb_output.video_wb_gain.r_gain,
				aaa_output.awb_output.video_wb_gain.g_gain, aaa_output.awb_output.video_wb_gain.b_gain);

			printf("\n0-automatic mode\n");
			printf("1-2800K mode\n");
			printf("2-4000K mode\n");
			printf("3-5000K mode\n");
			printf("4-6500K mode\n");
			printf("5-7500K mode\n");
			printf("6-flash mode\n");
			printf("7-fluorescent mode\n");
			printf("8-high fluorescent mode\n");
			printf("9-underwater mode\n");
			printf("10-custom mode\n");
			printf("11-outdoor mode\n");

			printf("Current AWB mode is:%d \n", wb_mode);

			if(imgflow_get_awb_method(&wb_method, current_chan_id) <0){
				printf("imgflow_get_awb_method error!\n");
				return -1;
			}
			if(wb_method != AWB_NORMAL){
				printf("If you want to set AWB mode, please set the awb method=AWB_NORMAL.\n");
				break;
			}
			printf("Choose AWB mode[%d~%d]:\n>", WB_AUTOMATIC, WB_MODE_NUMBER -1);
            SCANF_INT(&i);
            if(imgflow_set_awb_mode(i, current_chan_id) < 0){
				printf("imgflow_set_awb_mode error!\n");
                return -1;
			}
			break;
		case 'v':
			if(imgflow_get_awb_env(&wb_environment, current_chan_id) < 0){
				printf("imgflow_get_awb_env error!\n");
				return -1;
			}
			printf("\n0-indoor environment\n");
			printf("1-incandescent environment\n");
			printf("2-D4000 environment\n");
			printf("3-D5000 environment\n");
			printf("4-sunny environment\n");
			printf("5-cloudy environment\n");
			printf("6-flash environment\n");
			printf("7-fluorescent environment\n");
			printf("8-high fluorescent environment\n");
			printf("9-underwater environment\n");
			printf("10-custom environment\n");
			printf("11-outdoor environment\n");
			printf("12-automatic environment\n");

			printf("Current AWB environment is:%d \n", wb_environment);
			printf("Choose AWB environment[%d~%d]:\n>", WB_ENV_INDOOR, WB_ENV_NUMBER -1);
			SCANF_INT(&i);
			if(imgflow_set_awb_env(i,current_chan_id) < 0){
				printf("imgflow_set_awb_env error!\n");
				return -1;
			}
			break;
		case 'f':
			if(imgflow_get_awb_failure_remedy(&wb_failure_remedy, current_chan_id) < 0){
				printf("imgflow_get_awb_failure_remedy error!\n");
				return-1;
			}
			printf("\n0-fail_do_nothing\n");
			printf("1-const_gain\n");
			printf("Current AWB failure_remedy is:%d \n", wb_failure_remedy);
			printf("Choose AWB failure_remedy:\n>");
			SCANF_INT(&i);
			if(imgflow_set_awb_failure_remedy(i, current_chan_id) < 0){
				printf("imgflow_set_awb_failure_remedy error!\n");
				return -1;
			}
			break;
		case 'c':
			printf("Enter manual method\n");
			if(imgflow_set_awb_method(AWB_MANUAL, current_chan_id) < 0){
				printf("imgflow_set_awb_method error!\n");
				return -1;
			}
			//printf("Must put a gray card in the front of the lens at first\n");
			//printf("Then press any button\n");
			printf("Get AWB manual gain\n");
			getchar();
			if(imgflow_get_awb_manual_gain(&wb_gain, current_chan_id)<0){
				printf("imgflow_get_awb_manual_gain error!\n");
                return -1;
            }
			printf("\nCurrent WB manual gain is %d, %d, %d\n",
				wb_gain.r_gain, wb_gain.g_gain, wb_gain.b_gain);

			printf("Press Enter key to input new RGB gain...\n");
			getchar();
			printf("Input new R gain[256~4095]:\n> ");	
			SCANF_INT(&wb_gain.r_gain);
			printf("Input new G gain[256~4095]:\n> ");
			SCANF_INT(&wb_gain.g_gain);
			printf("Input new B gain[256~4095]:\n> ");
			SCANF_INT(&wb_gain.b_gain);

			printf("\nSet WB manual gain %d, %d, %d\n",
				wb_gain.r_gain, wb_gain.g_gain, wb_gain.b_gain);

			printf("Enter normal method:custom mode to change AWB gain \n");
			if(imgflow_set_awb_method(AWB_NORMAL, current_chan_id) < 0){
				printf("imgflow_set_awb_method error!\n");
                return -1;
            }
            usleep(100*1000);
            if (imgflow_set_awb_mode(WB_CUSTOM, current_chan_id) < 0) {
				printf("imgflow_set_awb_mode error!\n");
                return -1;
            }
            if(imgflow_set_awb_custom_gain(wb_gain, current_chan_id) < 0){
				printf("imgflow_set_awb_custom_gain error!\n");
				return -1;
            }
			break;
		case 's':
			if(imgflow_get_awb_speed(&i, current_chan_id) < 0){
				printf("imgflow_get_awb_speed error!\n");
				return -1;
			}
			printf("\nCurrent AWB speed is:%d \n", i);
			printf("Choose AWB speed (1~255, default is 128):\n> ");
			SCANF_INT(&i);
			if(imgflow_set_awb_speed(i, current_chan_id) < 0){
				printf("imgflow_set_awb_speed error!\n");
				return -1;
			}
			break;
		case 'q':
			exit_flag = 1;
			break;
		default:
			error_opt = 1;
			break;
		}
		if(exit_flag)
			break;
		if(error_opt == 0){
			show_white_balance_menu();
		}
		ch = getchar();
	}

	return 0;
}
/****************************************************
 *	Image Adjustment Settings
 ****************************************************/
static int show_adjustment_menu(void)
{
	printf("\n================ Image Adjustment Settings ================\n");
	printf("  j -- ADJ start or stop [Two State Input]\n");
	printf("  z -- freeze video [Two State Input]\n");
	printf("  d -- set fake linear mode [Two State Input]\n");
	printf("  l -- set color style [Enumeration Input]\n");
	printf("  k -- set black white mode [Two State Input]\n");
	printf("  b -- set brightness value [Integer Input]\n");
	printf("  a -- set saturation value [Integer Input]\n");
	printf("  h -- set hue value [Integer Input]\n");
	printf("  c -- set contrast strength [Integer Input]\n");
	printf("  s -- set sharpening strength level [Integer Input]\n");
	printf("  p -- set sharpness property ratio [One State Input]\n");
	printf("  f -- set mctf strength level [Integer Input]\n");
	printf("  m -- set mctf property ratio [One State Input]\n");
	printf("  w -- set white balance ratio [Double Integer Input]\n");
	printf("  i -- set CE input control [Two State Plus Integer Input]\n");
	printf("  o -- set CE output control [Two State Plus Integer Input]\n");
	printf("  t -- set CE boost control [Two State Plus Text Input]\n");
	printf("  E -- set CE coring strengh ratio [Text Input]\n");
	printf("  g -- set defog control strength [Two State Plus Integer Input]\n");
	printf("  e -- set color edit [Interactive Input]\n");
	printf("  C -- set position of vin crop window [Interactive Input]\n");
	printf("  q -- Return to upper level\n");
	printf("================================================\n");
	show_work_vin();
	printf("A > ");

	return 0;
}
static int adjustment_setting(int *adj_running)
{
	adj_running = adj_running;
	int i, exit_flag, error_opt,k;
	char ch;
	u32 j;
	int freeze_video_flag = 0;

	img_config_info_t img_cfg[CONFIG_AMBARELLA_MAX_CHANNEL_NUM] = {0};
	img_color_style color_style;
	sharpen_property_t p_shp_property;
	sharpen_property_t w_shp_property = {24, 64, 48, 255, 1, 64, 64, 64, 64, 64, 64, 64};
	mctf_property_t p_mctf_property;
	mctf_property_t w_mctf_property = {32, 192, 192, 160, 160};
	wb_ratio_t wb_ratio;
	ce_input_cntl_t input_cntl_g;
	ce_output_cntl_t output_cntl_g;
	ce_boost_cntl_t boost_cntl_g;
	ce_coring_cntl_t coring_strength_cntl;
	defog_cntl_t defog_cntl_g;
	int adj_status=0;

	u32 input_table[IK_CE_INPUT_TABLE_SIZE] = {
		0,6034,13579,20621,27222,33434,39301,44860,50140,55170,
		59969,64560,68960,73184,77246,81157,84928,89460,92089,96331,
		98795,102780,105102,108859,111051,114606,116683,120057,122031,125240,
		127121,130180,131976,134322,137184,139419,141063,143218,145851,147911,
		149431,151423,153862,155773,157184,159037,161306,163089,164407,166138,
		168262,169930,171166,172791,174787,176356,177519,179048,180932,182413,
		183511,184957,186738,188141,189181,191906,194891,197473,199683,202154,
		204864,207216,209234,211492,213977,216138,217991,220073,222365,224362,
		226079,228007,230136,231992,233591,235387,237374,239107,240602,242286,
		244147,245774,247179,248760,250512,252045,253368,256332,259393,262194,
		264756,267421,270179,272713,275033,277453,279966,282277,284399,286616,
		288922,291046,293001,295046,297176,299143,300955,302853,304832,306662,
		308350,310122,311971,313683,315263,316922,318658,320264,321749,324850,
		327954,330879,333638,336412,339198,341832,344323,346833,349361,351755,
		354024,356316,358629,360825,362909,365018,367150,369177,371105,373058,
		375034,376916,378708,380527,382370,384127,385802,387502,389229,390876,
		392448,395621,398749,401741,404605,407437,410238,412925,415504,418063,
		420598,423037,425383,427716,430033,432265,434418,436560,438692,440751,
		442739,444721,446696,448606,450451,452295,454135,455915,457638,459362,
		461084,462752,464368,467579,470718,473745,476663,479525,482334,485049,
		487674,490257,492796,495258,497645,499997,502316,504566,506754,508914,
		511046,513122,515140,517136,519110,521034,522908,524765,526602,528394,
		530145,531879,533597,535276,536916,540145,543292,546335,549280,552158,
		554970,557699,560348,562943,565485,567957,570365,572727,575047,577308,
		579513,581682,583815,585897,587931,589934,591910,593839,595727,597590,
		599428,601226,602988,604727,606445,608130,609781,613020,616169,619221,
		622181,625067,627881,630615,633277,635878,638421,640900,643317,645684,
		648004,650271,652485,654657,656790,658877,660919,662927,664900,666835,
		668729,670596,672433,674233,676002,677744,679462,681149,682806,686050,
		689200,692256,695224,698113,700927,703668,706334,708939,711482,713964,
		716386,718756,721076,723344,725564,727739,729872,731960,734006,736015,
		737989,739925,741823,743691,745528,747330,749102,750847,752564,754251,
		755911,759158,762308,765367,768339,771230,774045,776785,779456,782062,
		784605,787089,789513,791885,794205,796475,798696,800872,803005,805094,
		807142,809152,811126,813062,814963,816831,818668,820472,822245,823989,
		825706,827395,829057,832305,835457,838515,841489,844381,847196,849938,
		852610,855216,857759,860244,862670,865042,867362,869633,871854,874031,
		876164,878254,880303,882315,884289,886225,888126,889995,891831,893636,
		895410,897155,898872,900561,902222,905471,908622,911683,914657,917549,
		920364,923106,925779,928385,930930,933415,935841,938214,940534,942804,
		945027,947204,949337,951428,953477,955488,957462,959398,961301,963170,
		965006,966810,968585,970330,972047,973736,975398,978646,981798,984860,
		987833,990725,993542,996284,998957,1001563,1004108,1006593,1009019,1011392,
		1013713,1015983,1018205,1020383,1022516,1024607,1026656,1028667,1030641,1032579,
		1034481,1036349,1038186,1039991,1041765,1043510,1045227,1046916,1048575};

	u32 output_table[IK_CE_OUTPUT_TABLE_SIZE] = {
		0,0,0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0,0,0,
		0,1,1,1,1,1,1,1,1,1,
		1,1,1,2,2,2,2,2,2,2,
		2,3,3,3,3,3,3,4,4,4,
		4,4,5,5,5,5,6,6,6,7,
		7,7,8,8,8,9,9,9,10,10,
		11,11,12,12,13,13,14,15,15,16,
		16,17,18,19,19,20,21,22,23,24,
		25,26,27,28,29,30,32,33,34,36,
		37,39,40,42,44,46,47,49,51,53,
		56,58,60,63,65,68,70,73,76,79,
		82,86,89,93,97,100,104,109,113,117,
		122,127,132,137,143,149,155,161,167,174,
		181,188,195,203,211,220,228,237,247,257,
		267,278,289,300,312,324,337,351,365,379,
		394,410,426,443,460,479,498,517,538,559,
		581,605,629,653,679,706,734,763,794,825,
		858,892,927,964,1002,1042,1083,1126,1170,1217,
		1265,1315,1367,1421,1477,1536,1597,1660,1726,1794,
		1865,1939,2015,2095,2178,2264,2354,2447,2544,2645,
		2749,2858,2971,3089,3211,3338,3470,3607,3750,3899,
		4053,4213,4380,4553,4733,4921,5115,5318,5528,5747,
		5974,6211,6456,6712,6977,7253,7540,7839,8149,8471,
		8806,9155,9517,9893,10285,10692,11115,11554,12011,12486,
		12981,13494,14028,14583,15160,15759};

	s32 boost_table[IK_CE_BOOST_TABLE_SIZE] = {
		36,36,36,36,36,36,34,30,
		27,25,23,21,20,19,18,17,
		16,16,15,13,10,8,6,4,
		2,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0};

	show_adjustment_menu();
	ch = getchar();
	while(ch){
		exit_flag = 0;
		error_opt = 0;
		switch(ch){
		case 'j':
			if(imgflow_get_adj_status(&adj_status, current_chan_id) < 0){
				printf("imgflow_get_adj_status error!\n");
				return -1;
			}
			printf("\nAdjustment function is %srunning.\n", adj_status ? "" : "not ");
			printf("0 - Stop nAdjustment function, 1 - Start nAdjustment function\n>");
			SCANF_INT(&i);
			if(imgflow_set_adj_status(!!i, current_chan_id)<0){
				printf("imgflow_set_adj_status error!\n");
				return -1;
			}
			if(!!i>0){
				printf("The adjustment function has enabled.\n");
			}else{
				printf("The adjustment function has been disabled.\n");
			}
			break;
		case 'z':
			if(imgflow_get_video_freeze(&freeze_video_flag, current_chan_id) < 0){
				printf("imgflow_get_video_freeze error!\n");
				return -1;
			}
			printf("\nvideo is %sfreeze.\n", freeze_video_flag ? "" : "not ");
			printf("0 - not freeze video, 1 - freeze video\n>");
			SCANF_INT(&i);
			if(i != freeze_video_flag){
				if(imgflow_set_video_freeze(i, current_chan_id)){
					printf("imgflow_set_video_freeze error!\n");
					return -1;
				}
			}
			break;
		case 'd':
			if(imgflow_get_fake_linear_mode(&i, current_chan_id) < 0){
				printf("imgflow_get_fake_linear_mode error!\n");
				return -1;
			}
			printf("Current fake_linear_mode is %srunning\n", i ? "" : "not ");
			printf("\nset fake linear mode: 0 - disable, 1 - Enable\n> ");
			SCANF_INT(&i);
			if(imgflow_set_fake_linear_mode(i, current_chan_id) < 0){
				printf("imgflow_set_fake_linear_mode error!\n");
				return -1;
			}
			if(!!i>0){
				printf("The fake_linear_mode function has enabled.\n");
			}else{
				printf("The fake_linear_mode function has been disabled.\n");
			}
			break;
		case 'l':
			if(imgflow_get_color_style(&color_style, current_chan_id) < 0){
				printf("imgflow_get_color_style error!\n");
				return -1;
			}
			printf("\n0-tv\n");
			printf("1-pc\n");
			printf("3-custom\n");

			printf("Current image color style is %d\n", color_style);
			printf("Input new image color style: \n> ");
			SCANF_INT(&i);
			if(imgflow_set_color_style(i, current_chan_id) < 0){
				printf("imgflow_set_color_style error!\n");
				return -1;
			}
			break;
		case 'k':
			if(imgflow_get_bw_mode(&i, current_chan_id) < 0){
				printf("imgflow_get_bw_mode error!\n");
				return -1;
			}
			printf("\n0-diable\n");
			printf("1-enable\n");

			printf("Current black white mode is %d\n", i);
			printf("Input new black white mode: \n> ");
			SCANF_INT(&i);
			if(imgflow_set_bw_mode(i, current_chan_id) < 0){
				printf("imgflow_set_bw_mode error!\n");
				return -1;
			}
			break;
		case 'b':
			if(imgflow_get_color_brightness(&i, current_chan_id) < 0){
				printf("imgflow_get_color_brightness error!\n");
				return -1;
			}
			printf("\nCurrent brightness[range -255 ~ 255] is %d\n", i);
			printf("Input new brightness[range -255 ~ 255]: \n> ");
			SCANF_INT(&i);
			if(imgflow_set_color_brightness(i, current_chan_id) < 0){
				printf("imgflow_set_color_brightness error!\n");
				return -1;
			}
			break;
		case 'a':
			if(imgflow_get_color_saturation(&i, current_chan_id) < 0){
				printf("imgflow_get_color_saturation error!\n");
				return -1;
			}
			printf("\nCurrent saturation[unit=64; range 0 ~ 255] is %d\n", i);
			printf("Input new saturation[unit=64; range 0 ~ 255]: \n> ");
			SCANF_INT(&i);
			if(imgflow_set_color_saturation(i, current_chan_id) < 0){
				printf("imgflow_set_color_saturation error!\n");
				return -1;
			}
			break;
		case 'h':
			if(imgflow_get_color_hue(&i, current_chan_id) < 0){
				printf("imgflow_get_color_hue error!\n");
				return -1;
			}
			printf("\nCurrent hue[range -15 ~ 15] is %d\n", i);
			printf("Input new hue[range -15 ~ 15]: \n> ");
			SCANF_INT(&i);
			if(imgflow_set_color_hue(i, current_chan_id) < 0){
				printf("imgflow_set_hue error!\n");
				return -1;
			}
			break;
		case 'c':
			if(imgflow_get_contrast(&i, current_chan_id) < 0){
				printf("imgflow_get_contrast error!\n");
				return -1;
			}
			printf("\nCurrent contrast[range 0 ~ 128] is %d\n", i);
			printf("Input new contrast[range 0 ~ 128]: \n> ");
			SCANF_INT(&i);
			if(imgflow_set_contrast(i, current_chan_id) < 0){
				printf("imgflow_set_contrast error!\n");
				return -1;
			}
			break;
		case 's':
			if(imgflow_get_sharpening_strength(&j,current_chan_id) < 0){
				printf("imgflow_get_sharpening_strength error!\n");
				return -1;
			}
			printf("\nCurrent sharpen strength[range 0 ~ 11] is %d\n", j);
			printf("Input new sharpen strength[range 0 ~ 11]: \n> ");
			SCANF_INT(&j);
			if(imgflow_set_sharpening_strength(j,current_chan_id) < 0){
				printf("imgflow_set_sharpening_strength error!\n");
				return -1;
			}
			break;
		case 'p':
			if(imgflow_get_sharpen_property_ratio(&p_shp_property, current_chan_id) < 0){
				printf("imgflow_get_sharpen_property_ratio error!\n");
				return -1;
			}
			printf("\nCurrent Sharpen property ratio: %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d\n",
				p_shp_property.cfa_noise_level_ratio,                   //unit=8, range 24 ~ 192
				p_shp_property.cfa_extent_regular_ratio,                //unit=64
				p_shp_property.both_max_change_ratio,                   //unit=2, range 0 ~ 48
				p_shp_property.sharpen_CoringidxScale_ratio,            //unit=32
				p_shp_property.sharpen_fractionalBits,                  //unit=1, range 1 ~ 3
				p_shp_property.asf_alpha_max_ratio,                     //unit=64
				p_shp_property.asf_level_str_adj_str_ratio,             //unit=64
				p_shp_property.asf_directional_decide_ratio,            //unit=64
				p_shp_property.final_sharpen_fir_specify_ratio,         //unit=64
				p_shp_property.final_sharpen_fir_str_dir_ratio,         //unit=64
				p_shp_property.final_sharpen_fir_str_iso_ratio,         //unit=64
				p_shp_property.final_sharpen_sacle_coring_ratio);       //unit=64
			memcpy(&p_shp_property, &w_shp_property, sizeof(sharpen_property_t));
			if(imgflow_set_sharpen_property_ratio(p_shp_property, current_chan_id) < 0){
				printf("imgflow_set_sharpen_property_ratio error!\n");
				return -1;
			}
			printf("\nSetting Sharpen property ratio: %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d\n",
				p_shp_property.cfa_noise_level_ratio,                   //unit=8, range 24 ~ 192
				p_shp_property.cfa_extent_regular_ratio,                //unit=64
				p_shp_property.both_max_change_ratio,                   //unit=2, range 0 ~ 48
				p_shp_property.sharpen_CoringidxScale_ratio,            //unit=32
				p_shp_property.sharpen_fractionalBits,                  //unit=1, range 1 ~ 3
				p_shp_property.asf_alpha_max_ratio,                     //unit=64
				p_shp_property.asf_level_str_adj_str_ratio,             //unit=64
				p_shp_property.asf_directional_decide_ratio,            //unit=64
				p_shp_property.final_sharpen_fir_specify_ratio,         //unit=64
				p_shp_property.final_sharpen_fir_str_dir_ratio,         //unit=64
				p_shp_property.final_sharpen_fir_str_iso_ratio,         //unit=64
				p_shp_property.final_sharpen_sacle_coring_ratio);       //unit=64
			break;
		case 'f':
			if(imgflow_get_mctf_strength(&j, current_chan_id) < 0){
				printf("imgflow_get_mctf_strength error!\n");
				return -1;
			}
			printf("\nCurrent mctf strength[range 0 ~ 11] is %d\n", j);
			printf("Input new mctf strength[range 0 ~ 11]: \n> ");
			SCANF_INT(&j);
			if(imgflow_set_mctf_strength(j, current_chan_id) < 0){
				printf("imgflow_set_mctf_strength error!\n");
				return -1;
			}
			break;
		case 'm':
			if(imgflow_get_mctf_property_ratio(&p_mctf_property, current_chan_id) < 0){
				printf("imgflow_get_mctf_property_ratio error!\n");
				return -1;
			}
			printf("\nCurrent mctf property ratio: %d, %d, %d, %d, %d\n",
				p_mctf_property.mctf_alpha_ratio,               //unit=8, range 24 ~ 256
				p_mctf_property.mctf_threshold_ratio,           //unit=16, range 0 ~ 256
				p_mctf_property.mctf_adv_iso_noise_level_ratio, //unit=16, range 0 ~ 256
				p_mctf_property.mctf_temporal_max_change_ratio, //unit=16, range 0 ~ 256
				p_mctf_property.motion_detect_noise_base_ratio);//unit=16, range 0 ~ 256
			memcpy(&p_mctf_property, &w_mctf_property, sizeof(mctf_property_t));
			if(imgflow_set_mctf_property_ratio(p_mctf_property, current_chan_id) < 0){
				printf("imgflow_set_mctf_property_ratio error!\n");
				return -1;
			}
			printf("\nSetting mctf property ratio: %d, %d, %d, %d, %d\n",
				p_mctf_property.mctf_alpha_ratio,               //unit=8, range 24 ~ 256
				p_mctf_property.mctf_threshold_ratio,           //unit=16, range 0 ~ 256
				p_mctf_property.mctf_adv_iso_noise_level_ratio, //unit=16, range 0 ~ 256
				p_mctf_property.mctf_temporal_max_change_ratio, //unit=16, range 0 ~ 256
				p_mctf_property.motion_detect_noise_base_ratio);//unit=16, range 0 ~ 256
			break;
		case 'w':
			if(imgflow_get_wb_property_ratio(&wb_ratio, current_chan_id) < 0){
				printf("imgflow_get_wb_property_ratio error!\n");
				return -1;
			}
			printf("\nCurrent white balance ratio: wb_r_ratio = %d, wb_b_ratio = %d\n",
				wb_ratio.wb_r_ratio, wb_ratio.wb_b_ratio);
			printf("Input new white balance ratio_r[0,255]: \n>");
			SCANF_INT((int *)&wb_ratio.wb_r_ratio);
			printf("Input new white balance ratio_b[0,255]: \n>");
			SCANF_INT((int *)&wb_ratio.wb_b_ratio);
			if(imgflow_set_wb_property_ratio(wb_ratio, current_chan_id) < 0){
				printf("imgflow_set_wb_property_ratio error!\n");
				return -1;
			}
			break;
		case 'i':
			if(imgflow_get_ce_input_cntl(&input_cntl_g, current_chan_id) < 0){
				printf("imgflow_get_ce_input_cntl error!\n");
				return -1;
			}
			printf("\nCurrent CE input cntl: mode[0/1] = %d\n", input_cntl_g.mode);
			if(input_cntl_g.mode == 1){
				printf("Current CE input cntl: input_strength = %d\n", input_cntl_g.input_str);
			}else{
				printf("Current CE input cntl: input_table =  \n");
				for(i=0;i<(int)IK_CE_INPUT_TABLE_SIZE;i++){
					printf("%d  ", input_cntl_g.input_table[i]);
					if((i+1)%10==0){
						printf("\n");
					}
				}
				printf("\n");
			}
			printf("Input new CE input mode[0/1]: \n>");
			SCANF_INT(&k);
			if(k < 0 || k > 1){
				printf("input error! the valid range of CE input mode is [0/1]\n");
				return -1;
			}
			input_cntl_g.mode=k;
			if(imgflow_get_ce_output_cntl(&output_cntl_g, current_chan_id) < 0){
				printf("imgflow_get_ce_output_cntl error!\n");
				return -1;
			}
			if(output_cntl_g.mode == 1){
				printf("ce input mode must set to 1 when output mode is 1\n");
				input_cntl_g.mode = 1;
			}
			if(input_cntl_g.mode == 1){
				printf("Input new CE input strength[range 1~255]: \n>");
				SCANF_INT(&k);
				input_cntl_g.input_str=k;
			}else{
				memcpy(input_cntl_g.input_table, input_table, IK_CE_INPUT_TABLE_SIZE*sizeof(u32));
			}
			if(imgflow_set_ce_input_cntl(input_cntl_g, current_chan_id) < 0){
				printf("imgflow_set_ce_input_cntl error!\n");
				return -1;
			}
			break;
		case 'o':
			if(imgflow_get_ce_output_cntl(&output_cntl_g, current_chan_id) < 0){
				printf("imgflow_get_ce_output_cntl error!\n");
				return -1;
			}
			printf("\nCurrent CE output cntl: mode[0/1] = %d\n", output_cntl_g.mode);
			if(output_cntl_g.mode == 1){
				printf("Current CE output cntl: output_strength = %d\n", output_cntl_g.output_str);
			}else{
				printf("Current CE output cntl: output_table =  \n");
				for(i=0;i<(int)IK_CE_OUTPUT_TABLE_SIZE;i++){
					printf("%d  ", output_cntl_g.output_table[i]);
					if((i+1)%10==0){
						printf("\n");
					}
				}
				printf("\n");
			}
			printf("Input new CE output mode[0/1]: \n>");
			SCANF_INT(&k);
			if(k < 0 || k > 1){
				printf("input error! the valid range of CE output mode is [0/1]\n");
				return -1;
			}
			output_cntl_g.mode = k;
			if(output_cntl_g.mode == 1){
				printf("Input new CE output strength[range 1~255]: \n>");
				SCANF_INT(&k);
				output_cntl_g.output_str = k;
			}else{
				memcpy(output_cntl_g.output_table, output_table, IK_CE_OUTPUT_TABLE_SIZE*sizeof(u32));
			}
			if(imgflow_set_ce_output_cntl(output_cntl_g, current_chan_id) < 0){
				printf("imgflow_set_ce_output_cntl error!\n");
				return -1;
			}
			break;
		case 't':
			if(imgflow_get_ce_boost_cntl(&boost_cntl_g, current_chan_id) < 0){
				printf("imgflow_get_ce_boost_cntl error!\n");
				return -1;
			}
			printf("\nCurrent CE boost cntl: mode[0/1] = %d\n", boost_cntl_g.mode);
			if(boost_cntl_g.mode == 1){
				printf("Current CE boost cntl: boost_strength = \n");
				for(i=0;i<CE_BOOST_STR_SIZE;i++){
					printf("%d  ", boost_cntl_g.boost_str[i]);
				}
				printf("\n");
			}else{
				printf("Current CE boost cntl: boost_table =  \n");
				for(i=0;i<(int)IK_CE_BOOST_TABLE_SIZE;i++){
					printf("%d  ", boost_cntl_g.boost_table[i]);
					if((i+1)%8 == 0){
						printf("\n");
					}
				}
				printf("\n");
			}
			printf("Input new CE boost mode[0/1]: \n>");
			SCANF_INT(&k);
			if(k < 0 || k > 1){
				printf("input error! the valid range of CE boost mode is [0/1]\n");
				return -1;
			}
			boost_cntl_g.mode = k;
			if(boost_cntl_g.mode == 1){
				printf("Input new CE boost strength[range 1~255]: \n");
				printf("(Ex, 200,160,120,80,80,80,80,80) \n > ");
				if(scanf("%d,%d,%d,%d,%d,%d,%d,%d", &boost_cntl_g.boost_str[0], &boost_cntl_g.boost_str[1],
                    &boost_cntl_g.boost_str[2], &boost_cntl_g.boost_str[3], &boost_cntl_g.boost_str[4],
                    &boost_cntl_g.boost_str[5], &boost_cntl_g.boost_str[6], &boost_cntl_g.boost_str[7]) < 0){
                    printf("CE boost strength input error!\n");
                    return -1;
                };
			}else{
				memcpy(boost_cntl_g.boost_table, boost_table, IK_CE_BOOST_TABLE_SIZE*sizeof(s32));
			}
			if(imgflow_set_ce_boost_cntl(boost_cntl_g, current_chan_id) < 0){
				printf("imgflow_set_ce_boost_cntl error!\n");
				return -1;
			}
			break;
		case 'g':
			if(imgflow_get_defog_cntl(&defog_cntl_g, current_chan_id) < 0){
				printf("imgflow_get_defog_cntl error!\n");
				return -1;
			}
			printf("\nCurrent defog cntl: mode[0~1] = %d\n", defog_cntl_g.mode);
			if(defog_cntl_g.mode == 1){
				printf("Current defog strength cntl: defog_strength = \n");
				for(i=0;i<DEFOG_STR_SIZE;i++){
					printf("%d  ", defog_cntl_g.defog_str[i]);
				}
				printf("\n");
			}
			else{
				printf("the defog control is closed\n");
			}
			printf("Input new defog control mode[0~1]: \n>");
			SCANF_INT(&k);
			if(k < 0 || k > 1){
				printf("input error! the valid range of defog control mode is [0~1]\n");
				return -1;
			}
			defog_cntl_g.mode = k;
			if(defog_cntl_g.mode == 1){
				printf("Input new defog control strength[0~128]: \n");
				printf("(Ex, 6,5,4,2) \n > ");
				if(scanf("%d,%d,%d,%d", &defog_cntl_g.defog_str[0],
					&defog_cntl_g.defog_str[1],
					&defog_cntl_g.defog_str[2],
					&defog_cntl_g.defog_str[3]) < 0){
					printf("defog control strength input error!\n");
					return -1;
				}
			}
			else{
				printf("disable the defog control\n");
			}
			if(imgflow_set_defog_cntl(defog_cntl_g, current_chan_id) < 0){
				printf("imgflow_set_defog_cntl error!\n");
				return -1;
			}
			break;
		case 'e':
			color_edit_setting();
			break;
		case 'E':
			if(imgflow_get_ce_coring_strength_ratio(&coring_strength_cntl, current_chan_id) < 0){
				printf("imgflow_get_ce_coring_strength_ratio error!\n");
				return -1;
			}
			printf("\nCurrent CE coring strength ratio: %d\n",
				coring_strength_cntl.coring_gain_strength_ratio);
			printf("Input new CE coring strength ratio[%d,%d]: \n", IF_CE_PARAM_RATIO_MIN_ZERO, IF_CE_CORING_STR_RATIO_MAX);
			SCANF_INT((int *)&coring_strength_cntl.coring_gain_strength_ratio);
			if((coring_strength_cntl.coring_gain_strength_ratio < IF_CE_PARAM_RATIO_MIN_ZERO) || (coring_strength_cntl.coring_gain_strength_ratio > IF_CE_CORING_STR_RATIO_MAX)){
				printf("CE coring strength ratio input error!\n");
				return -1;
			}
			if(imgflow_set_ce_coring_strength_ratio(coring_strength_cntl, current_chan_id) < 0){
			printf("imgflow_set_ce_coring_strength_ratio error!\n");
				return -1;
			}
			break;
		case 'C':
			ik_vin_histogram_info_t crop_info = {0};
			ik_get_vin_histogram_info(current_chan_id, &crop_info);
			if(get_img_config(img_cfg) < 0){
				printf("get_img_config error!\n");
				return -1;
			}
			printf("\nInput the position of vin crop window \n (0 - full image(disable); 1 - left; 2 - right)\n> ");
			SCANF_INT(&i);
			if(i == 0){
				crop_info.crop_enable = 0;
			}else if(i == 1){
				crop_info.crop_enable = 1;
				crop_info.crop_col_start = 0;
				crop_info.crop_row_start = 0;
				crop_info.crop_width = img_cfg[current_chan_id].raw_width/2;
				crop_info.crop_height = img_cfg[current_chan_id].raw_height;
			}else if(i == 2){
				crop_info.crop_enable = 1;
				crop_info.crop_col_start = img_cfg[current_chan_id].raw_width/2;
				crop_info.crop_row_start = 0;
				crop_info.crop_width = img_cfg[current_chan_id].raw_width/2;
				crop_info.crop_height = img_cfg[current_chan_id].raw_height;
			}else{
				printf("Please input a valid option number!\n");
				break;
			}
			ik_set_vin_histogram_info(current_chan_id, &crop_info);
            break;
		case 'q':
			exit_flag = 1;
			break;
		default:
			error_opt = 1;
			break;
		}
		if(exit_flag)
			break;
		if(error_opt == 0){
			show_adjustment_menu();
		}
		ch = getchar();
	}

	return 0;
}
/****************************************************
 *	NN ISP Settings
 ****************************************************/
static int show_nnisp_menu(void)
{
	printf("\n================ NN ISP Settings ================\n");
	printf("  l -- img nnctrl log level setting\n");
	printf("  q -- Return to upper level\n");
	printf("================================================\n");
	show_work_vin();
	printf("A > ");

	return 0;
}
static int nn_isp_setting(void)
{
	char ch, error_opt;
	int l, quit_flag;

	show_nnisp_menu();
	ch = getchar();
	while(ch) {
		quit_flag = 0;
		error_opt = 0;
		switch(ch) {
		case 'l':
			printf("Current NN ISP log level: \t");
			imgflow_nn_get_loglevel();
			printf("Please input log level: 0: error, 1: info, 2: debug, 3:print\n");
			SCANF_INT(&l);
			imgflow_nn_set_loglevel(l);
			imgflow_nn_get_loglevel();
			break;
		case 'x':
			break;
		case 'q':
			quit_flag = 1;
			break;
		default:
			error_opt = 1;
			break;
		}
		if(quit_flag){
			break;
		}
		if(error_opt == 0){
			show_nnisp_menu();
		}
		ch = getchar();
	}

	return 0;
}
/****************************************************
 *	Dynamic change channel vsrc mapping
 ****************************************************/
static int show_dynamic_changing_menu()
{
	printf("\n======= dynamic change channel vsrc mapping menu ======\n");
	printf("  s -- show current vsrc id \n");
	printf("  c -- change vsrc id \n");
	printf("  q -- Return to upper level\n");
	printf("================================================\n");
	printf("A > ");

	return 0;
}

static int do_dynamic_change_vsrc(int chan_id, int vsrc_id)
{
	int former_vsrc;
	struct iav_video_proc vproc;

	if (imgflow_get_vsrc_id(chan_id, &former_vsrc) < 0) {
		printf("Failed to get vsrc id from AAA flow!\n");
		return -1;
	}
	memset(&vproc, 0, sizeof(struct iav_video_proc));
	if (former_vsrc == vsrc_id) {
		printf("vsrc_id[%d] doesn't change. Exit this change!\n", vsrc_id);
		return 0;
	}

	printf("========= Start dynamic chaning vsrc for chan[%d] =========\n", chan_id);
	printf("\t 1. stop AAA flow!\n");
	if (imgflow_set_ae_status(0, chan_id) < 0 || imgflow_set_awb_status(0, chan_id) < 0 || imgflow_set_adj_status(0, chan_id) < 0) {
		printf("Failed to stop AAA flow!\n");
		return -1;
	}
	printf("\t 2. switch to vsrc_id[%d] for chan[%d] \n", vsrc_id, chan_id);
	vproc.cid = IAV_VIDEO_PROC_VSRC_UPDATE;
	vproc.arg.vsrc_update.vsrc_id = vsrc_id;
	vproc.arg.vsrc_update.chan_id = chan_id;
	if (ioctl(fd_iav, IAV_IOC_CFG_VIDEO_PROC, &vproc) < 0) {
		perror("IAV_IOC_GET_VIDEO_PROC \n");
		printf("Failed to switch to vsrc[%d] for chan[%d]\n", vsrc_id, chan_id);
		return -1;
	} else {
		printf(" Successfully switch vsrc_id from [%d] to [%d] for chan[%d]\n\n", former_vsrc, vsrc_id, chan_id);
	}
	printf("\t 3. Update vsrc2chan map in AAA\n");
	if (imgflow_set_vsrc_id(chan_id, vsrc_id) < 0) {
		printf("Failed to set vsrc id[%d] for chan[%d] to AAA flow!\n", vsrc_id,chan_id);
		return -1;
	}
	printf("\t 4. Re-start AAA flow!\n");
	if (imgflow_set_ae_status(1, chan_id) < 0 || imgflow_set_awb_status(1, chan_id) < 0 || imgflow_set_adj_status(1, chan_id) < 0) {
		printf("Failed to start AAA flow!\n");
		return -1;
	}
	printf("Dynamic change vsrc is done!\n");

	return 0;
}

static int dynamic_change_channel_vsrc_map(void)
{
	char ch, error_opt;
	int quit_flag, vsrc_id;

	show_dynamic_changing_menu();
	ch = getchar();
	while(ch) {
		quit_flag = 0;
		error_opt = 0;
		switch(ch) {
		case 's':
			imgflow_get_vsrc_id(current_chan_id, &vsrc_id);
			printf("\n [chan_id : vsrc_id]: %d, %d\n", current_chan_id, vsrc_id);
			break;
		case 'c':
			printf("\n ========================== \n");
			printf("Input new vsrc id: ");
			SCANF_INT(&vsrc_id);
			printf("\n New vsrc id is %d. Start changing vsrc... \n", vsrc_id);
			if (do_dynamic_change_vsrc(current_chan_id, vsrc_id) < 0) {
				printf("Failed to change vsrc!\n");
			} else {
				printf("Successfully change vsrc!\n");
			}
			break;
		case 'q':
			quit_flag = 1;
			break;
		default:
			error_opt = 1;
			break;
		}
		if(quit_flag){
			break;
		}
		if(error_opt == 0){
			show_dynamic_changing_menu();
		}
		ch = getchar();
	}

	return 0;
}

/****************************************************
 *	Run interactive Settings
 ****************************************************/
static int run_interactive_mode()
{
	char ch, error_opt;
	int quit_flag;
	int aaa_running_flag = 1;
	int ae_running_flag = 1;
	int awb_running_flag = 1;
	int adj_running_flag = 1;
	show_menu();
	ch = getchar();
	while(ch){
		quit_flag = 0;
		error_opt = 0;
		switch(ch){
		case 'g':
			global_setting(&aaa_running_flag);
			break;
		case 'i':
			printf("*** statistics_data_setting ***\n");
			statistics_data_setting();
			break;
		case 'e':
			exposure_setting(&ae_running_flag);
			break;
		case 'w':
			white_balance_setting(&awb_running_flag);
			break;
		case 'a':
			adjustment_setting(&adj_running_flag);
			break;
		case 'n':
			nn_isp_setting();
			break;
		case 'd':
			dynamic_change_channel_vsrc_map();
			break;
		case 'x':
			break;
		case 'q':
			quit_flag = 1;
			break;
		default:
			error_opt = 1;
			break;
		}
		if(quit_flag){
			break;
		}
		if(error_opt == 0){
			show_menu();
		}
		ch = getchar();
	}

	return 0;
}

static void wait_irq_count(int num)
{
	do {
		ioctl(fd_iav, IAV_IOC_WAIT_NEXT_IDSP_FRAME, current_chan_id);
	} while(--num > 0);
}

void display_thread_proc(void)//just for debug
{
#define EAZY_DDS_LIB "/usr/lib/libeazy_dds.so"
typedef void* (* ea_dds_create_publisher)(char *msg_name, char *msg_type, u32 data_size, int qos_policy);
typedef int (* ea_dds_destroy_publisher)(void *publisher_data);
typedef int (* ea_dds_publisher_write)(void *publisher_data, void *private_msg);
	struct {
		u32 channel_id;
		u32 pts;
		char debug_info[4][128];
	} aaa_debug_info;
	u16 ae_target;
	u16 ae_cfa_luma;
	u16 ae_rgb_luma;
	int expo_num;
	img_config_info_t img_cfg[CONFIG_AMBARELLA_MAX_CHANNEL_NUM] = {0};
	aaa_output_t aaa_output = {0};

	int shutter_time[3] = {0};
	int sensor_gain_db[3] = {0};
	void *dds_lib = NULL;
	ea_dds_create_publisher ea_dds_create_publisher_f = NULL;
	ea_dds_destroy_publisher ea_dds_destroy_publiser_f = NULL;
	ea_dds_publisher_write ea_dds_publisher_write_f = NULL;
	void *aaa_publisher = NULL;
	int aaa_state = 0;

	if (NULL == dds_lib) {
		dds_lib = dlopen(EAZY_DDS_LIB, RTLD_NOW);
		if (!dds_lib) {
			printf("Failed to load library: %s\n", EAZY_DDS_LIB);
			goto DISPLAY_THREAD_EXIT;
		}
		ea_dds_create_publisher_f = (ea_dds_create_publisher) dlsym(dds_lib, "ea_dds_create_publisher_impl");
		ea_dds_destroy_publiser_f = (ea_dds_destroy_publisher) dlsym(dds_lib, "ea_dds_destroy_publisher");
		ea_dds_publisher_write_f = (ea_dds_publisher_write) dlsym(dds_lib, "ea_dds_publisher_write");
		if (!ea_dds_create_publisher_f || !ea_dds_destroy_publiser_f || !ea_dds_publisher_write_f) {
			printf("Failed to dynamic load APIs!\n");
			goto DISPLAY_THREAD_EXIT;
		}
	}
	aaa_publisher = ea_dds_create_publisher_f("amba_aaa_info", NULL, sizeof(aaa_debug_info), 0);
	if (aaa_publisher == NULL) {
		printf("Failed to create aaa publisher for easy dds!\n");
		goto DISPLAY_THREAD_EXIT;
	}

	while(display_loop_flag){
		wait_irq_count(1);
		if (imgflow_get_aaa_state(&aaa_state) < 0) {
			printf("imgflow_get_aaa_state error\n");
			goto DISPLAY_THREAD_EXIT;
		}
		if (aaa_state != AAA_STATE_STARTED) {
			usleep(33*1000);
			continue;
		}
		if (imgflow_get_video_pts(&aaa_debug_info.pts, channel_id) < 0) {
			printf("imgflow_get_video_pts error\n");
			goto DISPLAY_THREAD_EXIT;
		}
		if(imgflow_get_aaa_output(&aaa_output, channel_id)<0){
			printf("imgflow_get_aaa_output error\n");
			goto DISPLAY_THREAD_EXIT;
		}
		if(imgflow_get_sensor_shutter_time(shutter_time, channel_id) < 0){
			printf("imgflow_get_hdr_sensor_shutter_group error!\n");
			goto DISPLAY_THREAD_EXIT;
		}
		if(imgflow_get_sensor_agc(sensor_gain_db, channel_id) < 0){
			printf("imgflow_get_sensor_agc error!\n");
			goto DISPLAY_THREAD_EXIT;
		}
		if(imgflow_get_ae_target(&ae_target,channel_id)<0){
			printf("imgflow_get_ae_target error\n");
			goto DISPLAY_THREAD_EXIT;
		}
		if(imgflow_get_cfa_luma(&ae_cfa_luma,channel_id)){
			printf("imgflow_get_cfa_luma error!\n");
			goto DISPLAY_THREAD_EXIT;
		}
		if(imgflow_get_rgb_luma(&ae_rgb_luma,channel_id)){
			printf("imgflow_get_rgb_luma error!\n");
			goto DISPLAY_THREAD_EXIT;
		}
		if(get_img_config(img_cfg)<0){
			printf("get_img_config error!\n");
			goto DISPLAY_THREAD_EXIT;
		}
		aaa_debug_info.channel_id = channel_id;
		expo_num=img_cfg[channel_id].expo_num;
		switch(expo_num) {
		case 1:
			snprintf(aaa_debug_info.debug_info[3], sizeof(aaa_debug_info.debug_info[3]),"shutter=[%d,0,0],agc=[%d,0,0],extra_dgain=%d,ae_target=%d,ae_luma=%d",
				aaa_output.ae_output[0].shutter_index, aaa_output.ae_output[0].agc_index,
				aaa_output.extra_gain,ae_target,ae_cfa_luma);
			snprintf(aaa_debug_info.debug_info[2], sizeof(aaa_debug_info.debug_info[2]),"shutter=[1/%d,0,0]s,agc=[%d,0,0]db",
				DIV_ROUND(512000000, shutter_time[0]),sensor_gain_db[0]>>24);
			break;
		case 2:
			snprintf(aaa_debug_info.debug_info[3], sizeof(aaa_debug_info.debug_info[3]),"shutter=[%d,%d,0],agc=[%d,%d,0],extra_dgain=%d,ae_target=%d,ae_luma=%d",
				aaa_output.ae_output[0].shutter_index, aaa_output.ae_output[1].shutter_index,
				aaa_output.ae_output[0].agc_index, aaa_output.ae_output[1].agc_index,
				aaa_output.extra_gain,ae_target,ae_cfa_luma);
			snprintf(aaa_debug_info.debug_info[2], sizeof(aaa_debug_info.debug_info[2]),"shutter=[1/%d,1/%d,0]s,agc=[%d,%d,0]db,sht_ratio=%0.2f",
				DIV_ROUND(512000000, shutter_time[0]), DIV_ROUND(512000000, shutter_time[1]),
				sensor_gain_db[0]>>24,sensor_gain_db[1]>>24,
				(float)aaa_output.ae_output[0].shutter_index / aaa_output.ae_output[1].shutter_index);
			break;
		case 3:
			snprintf(aaa_debug_info.debug_info[3], sizeof(aaa_debug_info.debug_info[3]),"shutter=[%d,%d,%d],agc=[%d,%d,%d],extra_dgain=%d,ae_target=%d,ae_luma=%d",
				aaa_output.ae_output[0].shutter_index, aaa_output.ae_output[1].shutter_index, aaa_output.ae_output[2].shutter_index,
				aaa_output.ae_output[0].agc_index, aaa_output.ae_output[1].agc_index, aaa_output.ae_output[2].agc_index,
				aaa_output.extra_gain,ae_target,ae_cfa_luma);
			snprintf(aaa_debug_info.debug_info[2], sizeof(aaa_debug_info.debug_info[2]),"shutter=[1/%d,1/%d,1/%d]s,agc=[%d,%d,%d]db",
				DIV_ROUND(512000000, shutter_time[0]), DIV_ROUND(512000000, shutter_time[1]), DIV_ROUND(512000000, shutter_time[2]),
				sensor_gain_db[0]>>24,sensor_gain_db[1]>>24,sensor_gain_db[2]>>24);
			break;
		default:
			printf("please confirm expo number of channel[%d]\n", channel_id);
			goto DISPLAY_THREAD_EXIT;
		}

		snprintf(aaa_debug_info.debug_info[1], sizeof(aaa_debug_info.debug_info[1]),"Rgain=%d,Ggain=%d,Bgain=%d",
			aaa_output.awb_output.video_wb_gain.r_gain,aaa_output.awb_output.video_wb_gain.g_gain,aaa_output.awb_output.video_wb_gain.b_gain);
		snprintf(aaa_debug_info.debug_info[0], sizeof(aaa_debug_info.debug_info[0]),"expo_num=%d",
			expo_num);
		//printf("%s\n",debug_info_str);
		if (ea_dds_publisher_write_f(aaa_publisher, &aaa_debug_info) < 0) {
			printf("Failed to write data to easy dds!\n");
			goto DISPLAY_THREAD_EXIT;
		}
	}
DISPLAY_THREAD_EXIT:
	if (aaa_publisher != NULL && ea_dds_destroy_publiser_f(aaa_publisher) < 0) {
		printf("Failder to destory aaa publisher!\n");
	}
	if (dds_lib) {
		dlclose(dds_lib);
		dds_lib = NULL;
	}
}

void destroy_display_thread()
{
	if(thread_display_on_screen!=0){
		display_loop_flag = 0;
		if( pthread_join(thread_display_on_screen, NULL)!=0) {
			printf("pthread join fail\n");
		};
		thread_display_on_screen=0;
	}
}

int main(int argc, char **argv)
{
	product_info_t product_info;
	signal(SIGINT, sigstop);
	signal(SIGQUIT, sigstop);
	signal(SIGTERM, sigstop);

	if(argc<=1){
		usage();
		return -1;
	}
	if (init_param(argc, argv) < 0) {
		return -1;
	}
	if ((fd_iav = open("/dev/iav", O_RDWR, 0)) < 0) {
		perror("open /dev/iav");
		return -1;
	}

	//Register custom operations implemented in custom_img_flow_op.c, ex. IR led control.
	if (register_custom_img_flow_op() < 0) {
		return -1;
	}
	//load product config
	if(load_product_info_enable){
		if(get_product_lua_config(&product_info,product_file,CONFIG_AMBARELLA_MAX_CHANNEL_NUM)<0){
			return -1;
		}else{
			set_product_config(&product_info);
		}
	}
	if(create_img_flow(fd_iav)<0){
		return -1;
	}
	if(calibration_enable){
		usleep(100*1000);
		if(load_calibration_raw_enable){
			if(run_calibration_mode(calibration_mode, channel_id, calibration_raw) < 0){
				printf("run_calibration_mode load raw error\n");
				return -1;
			}
		}else{
			if(run_calibration_mode(calibration_mode, channel_id, NULL) < 0){
				printf("run_calibration_mode error\n");
				return -1;
			}
		}
		printf("calibration calc done!\n");
		return 0;
	}
	if(display_enable){
		if((pthread_create(&thread_display_on_screen,NULL,(void*)display_thread_proc,NULL)!=0)){
			printf("create a new thread fail!\n");
		}
	}
	if(debug_enble){

	}
	if(interactive_enble){
		usleep(33*1000);
		if (run_interactive_mode() < 0) {
			printf("run_interactive_mode error\n");
			return -1;
		}
		destroy_display_thread();
		if (destroy_img_flow() < 0) {
			printf("destroy_img_flow error!\n");
			return -1;
		}
		close(fd_iav);
		exit(1);
	}
	while (1) {
		usleep(33*1000);
	}
	return 0;

}
