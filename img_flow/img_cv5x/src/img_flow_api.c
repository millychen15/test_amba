/*
 * img_flow_api.c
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
#include <basetypes.h>

#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include "basetypes.h"

#include "iav_common.h"
#include "iav_ioctl.h"

#include "img_struct_arch.h"
#include "img_flow_func.h"
#include "img_flow_api.h"
#include "img_generic_arch.h"

extern img_gen_info_t amba_img_flow_info;
extern product_info_t g_product_info;

int create_img_flow(int fd_iav)
{
	//printf("***create_img_flow--start\n");
	int retry = 3;
	memset(&amba_img_flow_info, 0, sizeof(amba_img_flow_info));
	amba_img_flow_info.fd_iav = fd_iav;
	amba_img_flow_info.aaa_state = AAA_STATE_STOPPED;
	amba_img_flow_info.wait_aaa = 1;
	
	if(init_aaa_flow_sem()<0){
		//printf("***create_img_flow--init_aaa_flow_sem failed\n");
		return -1;
	}
	if (init_netlink(fd_iav) < 0) {
		//printf("***create_img_flow--init_netlink failed\n");
		IFA_ERROR("init_netlink\n");
		return -3;
	}
	if (img_gen_dl_nnctrl_open() < 0) {
		//printf("***create_img_flow--img_gen_dl_nnctrl_open() < 0\n");
		IFA_INFO("dlopen img nnctrl library\n");
	}
	//printf("***create_img_flow--init_product_info: start\n");
	init_product_info(&g_product_info);
	//printf("***create_img_flow--init_product_info: end\n");

	while (amba_img_flow_info.wait_aaa) {
		//printf("***create_img_flow--while wait_aaa: loop start\n");

		if (0 != wait_aaa_flow_sem(0)) {
			//printf("***create_img_flow--while 0 != wait_aaa_flow_sem(0)\n");
			IFA_ERROR("can't wait sem from netlink loop\n");
			--retry;
			if (retry == 0) {
				//printf("***create_img_flow--while retry=0\n");
				IFA_ERROR("reach max retry times, break loop\n");
				break;
			}
		} else {
			//printf("***create_img_flow--while else\n");
			break;
		}
	//	usleep(30000);
	
		if (amba_img_flow_info.aaa_state == AAA_STATE_STARTED) {
			//printf("***create_img_flow--amba_img_flow_info.aaa_state = %d\n", AAA_STATE_STARTED);
			break;
		}
		//printf("***create_img_flow--while wait_aaa: loop end\n");
	}
	//printf("***create_img_flow--while wait_aaa: end\n");

	amba_img_flow_info.wait_aaa = 0;
	if (amba_img_flow_info.aaa_state != AAA_STATE_STARTED) {
		//printf("***create_img_flow--amba_img_flow_info.aaa_state %d != %d\n",AAA_STATE_STARTED);
		return -4;
	}
	return 0;
}

int destroy_img_flow(void)
{
	int ret = 0;
	if (amba_img_flow_info.wait_aaa) {
		amba_img_flow_info.wait_aaa = 0;
		signal_aaa_flow_sem();
	}

	if ((ret = send_image_msg_stop_aaa()) < 0) {
		IFA_ERROR("stop_aaa_task\n");
		ret = -1;
	}
	img_gen_dl_nnctrl_close();
	deinit_netlink();

	return ret;
}

int get_img_config(img_config_info_t *p_img_cfg)
{
	int rval = 0, i;
	do{
		if(p_img_cfg == NULL){
			IFA_ERROR("the input of get_aaa_file_info have NULL pointer\n");
			rval = -1;
			break;
		}
		for(i = 0; i < amba_img_flow_info.chan_num; i++){
			p_img_cfg[i] = amba_img_flow_info.flow_chan_pkg[i].img_cfg;
		}
	}while(0);

	return rval;
}
extern int (*led_dev_op)(int chan_id, u8 op, void *p_data);
extern void *g_ptr;

void register_img_flow_api(img_gen_extra_func_t *p_extra_func, void *p_data)
{
	g_ptr = p_data;
	if (p_extra_func->do_update_prepare_aaa_data!=NULL) {
		amba_img_flow_info.extra_func.do_update_prepare_aaa_data = p_extra_func->do_update_prepare_aaa_data;
	}

	if (p_extra_func->do_extra_prepare_aaa!=NULL) {
		amba_img_flow_info.extra_func.do_extra_prepare_aaa = p_extra_func->do_extra_prepare_aaa;
	}

	if (p_extra_func->do_extra_start_aaa!=NULL) {
		amba_img_flow_info.extra_func.do_extra_start_aaa = p_extra_func->do_extra_start_aaa;
	}

	if (p_extra_func->do_extra_stop_aaa!=NULL) {
		amba_img_flow_info.extra_func.do_extra_stop_aaa = p_extra_func->do_extra_stop_aaa;
	}

	if (p_extra_func->do_ir_led_ctrl!=NULL) {
		led_dev_op =amba_img_flow_info.extra_func.do_ir_led_ctrl =p_extra_func->do_ir_led_ctrl;
	}
}

int get_aaa_file_info(bin_file_t *p_file_info)
{
	int rval = 0;
	bin_file_t *bin_file = &amba_img_flow_info.flow_chan_pkg[p_file_info->chan_id].file_data[p_file_info->file_type_id];
	do{
		if(p_file_info == NULL){
			IFA_ERROR("the input of get_aaa_file_info have NULL pointer\n");
			rval = -1;
			break;
		}
		memcpy(p_file_info, bin_file, sizeof(bin_file_t));
	}while(0);

	return rval;
}

int set_product_config(product_info_t *p_product_info)
{
	int rval = 0;
	do{
		if(p_product_info == NULL){
			IFA_ERROR("the input of set_product_config have NULL pointer\n");
			rval = -1;
			break;
		}
		init_product_info(&g_product_info);
		memcpy(&g_product_info, p_product_info, sizeof(product_info_t));
		IFA_INFO("version=%x, mod_time=%x, path=%s\n",
			g_product_info.version,g_product_info.mod_time,g_product_info.aaa_iq_config_lua_path);
	}while(0);

	return rval;
}

int get_product_config(product_info_t *p_product_info)
{
	int rval = 0;
	do {
		if (p_product_info == NULL) {
			IFA_ERROR("the input of get_product_config has NULL pointer!\n");
			rval = -1;
			break;
		}
		init_product_info(&g_product_info);
		memcpy(p_product_info, &g_product_info, sizeof(product_info_t));
	} while(0);

	return rval;
}
