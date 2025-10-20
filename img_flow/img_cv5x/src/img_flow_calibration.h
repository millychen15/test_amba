/*******************************************************************************
 * img_flow_calibration.h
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

// #include "AmbaDataType.h"
// #include "AmbaDSP_ImgDef.h"
#include "img_struct_arch.h"

#define WDR_SENSOR_HIST_LINE  4
#define CALIB_AE_LINE_NUM	4

#define	CALIB_PARAM_PATH	"/usr/share/ambarella/idsp/calibration/calib_param"
#define	CALIB_CA_PARAM_PATH	"/usr/share/ambarella/idsp/calibration/calib_param"
#define MAX_NUM_CAWARP_TABLE 1536

enum {
	AMBA_FORMAT = 0,
	CUSTOM_FORMAT,
	OTHER,
};


enum {
	AWB_LOW_TEMPERATURE = 0,
	AWB_HIGH_TEMPERATURE,
	AWB_CT_MODE_NUMBER,
};

enum {
	BRIGHT_BAD_PIXEL = 0,
	DARK_BAD_PIXEL,
	BPC_MODE_NUMBER,
};

/*enum {
	CALIB_TIMING = 0,
	CALIB_VIGNEET,
	CALIB_AWB_LOW_TEMP,
	CALIB_AWB_HIGH_TEMP,
	CALIB_BPC_BRIGHT_ONLY,
	CALIB_BPC_DARK_ONLY,
	CALIB_BPC_MERGE_BRIGHT_AND_DARK,
	CALIB_CA,
};*/

typedef struct calib_config_s {
	u8 work_mode;
	u8 chan_id;
	int fd_iav;
	int vin_chan_num;
	img_config_info_t* img_config;
	img_vin_info_t* vin_aaa_info;
	char* p_raw_file;
}calib_config_t;

typedef struct raw_cap_config_s {
	size_t addr_offset;
	u32 cap_size;
	u32 cap_count;
	u32 cap_width;
	u32 cap_height;
}raw_cap_config_t;

typedef struct awb_param_s {
	u16 low_red_target;
	u16 low_green_target;
	u16 low_blue_target;
	u16 high_red_target;
	u16 high_green_target;
	u16 high_blue_target;
	u16 calib_threshold;
}awb_param_t;

typedef struct lsc_param_s {
	u16 flicker_mode;
	u16 ae_target_ratio;
	u16 compensate_ratio;
	u16 manual_centerx;
	u16 manual_centery;
	u16 manual_strength;
}lsc_param_t;

typedef struct bpc_param_s {
	u16 bright_block_width;
	u16 bright_block_height;
	u16 bright_up_threshold;
	u16 bright_low_threshold;
	u16 bright_raw_cap_count;
	u16 bright_agc_index;
	u16 bright_shutter_row;
	u16 dark_block_width;
	u16 dark_block_height;
	u16 dark_up_threshold;
	u16 dark_low_threshold;
	u16 dark_raw_cap_count;
	u16 dark_agc_index;
	u16 dark_shutter_row;
}bpc_param_t;

typedef struct ca_param_s {
	u32 ca_enable;
	double sensor_cellsize;
	u32 sensor_startx;
	u32 sensor_starty;
	u32 sensor_width;
	u32 sensor_height;
	u32 tblength;
	double *rrealtbl;
	double *brealtbl;
	double *expectbl;
	u32 centerx;
	u32 centery;
	u32 compensateratio;
	u32 rratio;
	u32 tilewidth;
	u32 tileheight;
}ca_param_t;

typedef struct calib_param_s {
	awb_param_t awb[IMG_MAX_VIN_CHANNEL_NUM];
	lsc_param_t lsc[IMG_MAX_VIN_CHANNEL_NUM];
	bpc_param_t bpc[IMG_MAX_VIN_CHANNEL_NUM];
	ca_param_t ca[IMG_MAX_VIN_CHANNEL_NUM];
}calib_param_t;

void do_calibration_process(calib_config_t* p_calib_cfg);
int run_calibration_mode(u8 mode, u8 chan_id, char* p_raw_file);

