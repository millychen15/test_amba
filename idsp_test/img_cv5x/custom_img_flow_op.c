/*******************************************************************************
 * custom_img_flow_op.c
 *
 * Copyright (c) 2021 Ambarella International LP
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include "img_flow_api.h"
#include "iav_ioctl.h"


#ifdef CONFIG_BSP_BOARD_CV25M_JANUS
/****** Custom Operation Enable Flags ******/
static int enable_ir_led_ctrl_reg = 1;
/*******************************************/

extern int fd_iav;
static int g_ir_led_work_mode = -1;
static void enable_night_led_work_mode(int fd_iav, int enable)
{
	struct iav_custom_cfg custom_cfg;
	struct iav_custom_vin_led_ctrl *vin_led_ctrl = &custom_cfg.arg.vin_led_ctrl;

	memset(&custom_cfg, 0, sizeof(custom_cfg));
	custom_cfg.cmd_code = IAV_CUSTOMCMD_GET_VIN_LED_CTRL;
	ioctl(fd_iav, IAV_IOC_CUSTOM_CMDS, &custom_cfg);

	if (g_ir_led_work_mode < 0) {
		g_ir_led_work_mode = vin_led_ctrl->night_led_work_mode;
	}

	if (vin_led_ctrl->night_led_gpio) {
		custom_cfg.cmd_code = IAV_CUSTOMCMD_CFG_NIGHT_LED_RT_CTRL;
		/* on interlace with structured-light. */
		vin_led_ctrl->night_led_work_mode = enable ?
			g_ir_led_work_mode : IAV_NIGHT_LED_MODE_OFF;
		ioctl(fd_iav, IAV_IOC_CUSTOM_CMDS, &custom_cfg);
	}
}

static int ir_led_ctrl(int chan_id, u8 op, void *p_data)
{
	if (op == IR_LED_CONTROL_DO_NOTHING) {

	} else if (op == IR_LED_CONTROL_TURN_ON) {
		enable_night_led_work_mode(fd_iav, 1);
	} else if (op == IR_LED_CONTROL_TURN_OFF) {
		enable_night_led_work_mode(fd_iav, 0);
	}
	return 0;
}

#else
/****** Custom Operation Enable Flags ******/
static int enable_ir_led_ctrl_reg = 0;
/*******************************************/

/**** Custom Operation Implementations ****/
static int ir_led_ctrl(int chan_id, u8 op, void *p_data)
{
	chan_id = chan_id;
	p_data = p_data;
	if (op == IR_LED_CONTROL_DO_NOTHING) {//init
		//system("/usr/local/bin/amba_debug -g	44 -d0");
	} else if (op == IR_LED_CONTROL_TURN_ON) {//on
		//system("/usr/local/bin/amba_debug -g	44 -d1");
	} else if(op == IR_LED_CONTROL_TURN_OFF) {//off
		//system("/usr/local/bin/amba_debug -g	44 -d2");
	}
	return 0;
}
/*******************************************/

#endif

int register_custom_img_flow_op(void)
{
	//////Here is the sample code to register ir_led_dev control////
	img_gen_extra_func_t extra_func;
	memset(&extra_func, 0, sizeof(img_gen_extra_func_t));
	extra_func.do_ir_led_ctrl = \
		(enable_ir_led_ctrl_reg == 1) ? ir_led_ctrl : NULL;
	register_img_flow_api(&extra_func, NULL);
	//////End///////////////////////////////////////////////
	return 0;
}
