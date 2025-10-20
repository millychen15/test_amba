/*
 * img_flow_sensor_name.c
 *
 * History:
 *   Nov 14, 2019 - [jhchen] created file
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

#include "basetypes.h"
#include "iav_vin_common.h"
#include "img_flow_func.h"

const sensor_t amba_3a_supported_sensors[] = {
	/* Panasonic Sensor */
	/* OV Sensor */
	{SENSOR_OV2311, "ov2311"},//dms
	{SENSOR_OS08A10, "os08a10"},//ipc
	{SENSOR_OS05A10, "os05a10"},//ipc
	{SENSOR_OS05B10, "os05b10"},//ipc
	/* Sony Sensor */
	{SENSOR_IMX178, "imx178"},//ipc
	{SENSOR_IMX226, "imx226"},//ipc
	{SENSOR_IMX264, "imx264"},//ipc
	{SENSOR_IMX274, "imx274"},//ipc
	{SENSOR_IMX327, "imx327"},//ipc
	{SENSOR_IMX290, "imx290"},//ipc
	{SENSOR_IMX334, "imx334"},//ipc
	{SENSOR_IMX335, "imx335"},//ipc
	{SENSOR_IMX412, "imx412"},//ipc
	{SENSOR_IMX455, "imx455"},//ipc
	{SENSOR_IMX462, "imx462"},//ipc
	{SENSOR_IMX464, "imx464"},//ipc
	{SENSOR_IMX492, "imx492"},//ipc
	{SENSOR_IMX515, "imx515"},//ipc
	{SENSOR_IMX571, "imx571"},//ipc
	{SENSOR_IMX577, "imx577"},//ipc
	{SENSOR_IMX586, "imx586"},//ipc
	{SENSOR_IMX662, "imx662"},//ipc
	{SENSOR_IMX664, "imx664"},//ipc
	{SENSOR_IMX675, "imx675"},//ipc
	{SENSOR_IMX678, "imx678"},//ipc
	{SENSOR_IMX715, "imx715"},//ipc
	/* Onsemi Sensor */
	{SENSOR_AR0230, "ar0230"},//ipc
	{SENSOR_AR0239, "ar0239"},//ipc
	{SENSOR_AR0820, "ar0820"},//ipc
	{SENSOR_AR0822, "ar0822"},//ipc
	{SENSOR_AR2020, "ar2020"},//ipc
	{SENSOR_XGS12000, "xgs12000"},//ipc
	/*Silicon Optronics Sensor*/
	/*HiMax Sensor*/
	/* Lontium Decoder */
	/* TML Sensor */
	/* SmartC Sensor */
	/* Brillnics Sensor */
};
int get_amba_3a_supported_sensor_list_size()
{
	return (sizeof(amba_3a_supported_sensors) / sizeof(amba_3a_supported_sensors[0]));
}
