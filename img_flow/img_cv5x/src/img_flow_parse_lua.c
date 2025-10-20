/*
 * img_flow_parse_lua.c
 *
 * History:
 *   Oct 29, 2019 - [jhchen] created file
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
#include "img_struct_arch.h"
#include "img_flow_func.h"

#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>

static int G_version=0;  // config version
static int G_mod =0;
static int G_input_table_num=0;
static int G_output_table_num=0;
static int G_boost_str_num=0;
static int G_boost_table_num=0;
static int G_meter_roi_num=0;
static int G_awb_meter_roi_num=0;
static int G_defog_str_num=0;

#define size_of_array(array) (sizeof(array)/sizeof(array[0]))

struct aaa_img_color_style{
    const char* name;
    img_color_style color_style;
};

static const struct aaa_img_color_style G_img_color_style[] = {
    {"tv",IMG_COLOR_TV},
    {"pc",IMG_COLOR_PC},
    {"still",IMG_COLOR_STILL},
    {"custom",IMG_COLOR_CUSTOM},
    {"number",IMG_COLOR_NUMBER},
};

struct aaa_awb_envi{
    const char* name;
    awb_environment_t awb_envi;
};

static const struct aaa_awb_envi G_awb_envi[] = {
    {"indoor",WB_ENV_INDOOR},
    {"incandescent",WB_ENV_INCANDESCENT},
    {"d4000",WB_ENV_D4000},
    {"d5000",WB_ENV_D5000},
    {"sunny",WB_ENV_SUNNY},
    {"cloudy",WB_ENV_CLOUDY},
    {"flash",WB_ENV_FLASH},
    {"fluorescent",WB_ENV_FLUORESCENT},
    {"fluorescent_h",WB_ENV_FLUORESCENT_H},
    {"underwater",WB_ENV_UNDERWATER},
    {"custom",WB_ENV_CUSTOM},
    {"outdoor",WB_ENV_OUTDOOR},
    {"automatic",WB_ENV_AUTOMATIC},
    {"number",WB_ENV_NUMBER},
};

struct aaa_awb_ctl_mode{
    const char* name;
    awb_control_mode_t awb_mode;
};

static const struct aaa_awb_ctl_mode G_awb_ctl_mode[] = {
    {"automatic",WB_AUTOMATIC},
    {"incandescent",WB_INCANDESCENT},
    {"d4000",WB_D4000},
    {"d5000",WB_D5000},
    {"sunny",WB_SUNNY},
    {"cloudy",WB_CLOUDY},
    {"flash",WB_FLASH},
    {"fluorescent",WB_FLUORESCENT},
    {"fluorescent_h",WB_FLUORESCENT_H},
    {"underwater",WB_UNDERWATER},
    {"custom",WB_CUSTOM},
    {"outdoor",WB_OUTDOOR},
    {"number",WB_MODE_NUMBER},
};

struct aaa_awb_work_method{
    const char* name;
    awb_work_method_t work_method;
};

static const struct aaa_awb_work_method G_awb_work_method[]={
    {"normal",AWB_NORMAL},
    {"manual",AWB_MANUAL},
    {"grey_world",AWB_GREY_WORLD},
    {"method_number",AWB_METHOD_NUMBER},
};

struct aaa_awb_fail_remedy{
    const char* name;
    awb_failure_remedy_t fail_remedy;
};

static const struct aaa_awb_fail_remedy G_awb_fail_remedy[]={
    {"fail_do_nothing",AWB_FAIL_DO_NOTHING},
    {"const_gain",AWB_FAIL_CONST_GAIN},
    {"fail_number",AWB_FAIL_NUMBER},
};

static int aaa_is_item_exist_str(lua_State* L,const char* item){
    int is_exist=1;
    lua_pushstring(L,item);
    lua_gettable(L,-2);
    if(lua_isnil(L,-1)){
        is_exist=0;
    }
    lua_pop(L,1);

    return is_exist;
}

static int aaa_is_item_exist_int(lua_State *L, const int item_index){
    int is_exist=1;
    lua_pushinteger(L,item_index+1);
    lua_gettable(L,-2);
    if(lua_isnil(L,-1)){
        is_exist=0;
    }
    lua_pop(L,1);

    return is_exist;
}

static int aaa_get_int_item_str(lua_State *L, const char *item, int* item_value){
    int rtn_value=0;
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);
        *item_value=lua_tointeger(L,-1);
        lua_pop(L,1);
    }else{
        rtn_value=-1;
    }

    return rtn_value;
}

static int aaa_get_str_item_str(lua_State *L, const char *item, char *item_value){
    int rtn_value=0;
    const char* tmp_str=NULL;
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);
        tmp_str=lua_tostring(L,-1);
        memcpy(item_value,tmp_str,strlen(tmp_str)+1);
        lua_pop(L,1);
    }
    else{
        rtn_value=-1;
    }
    return rtn_value;
}

static int aaa_get_int_item_int(lua_State *L, const int item_index, int *item_value){
    int rtn=0;
    if(aaa_is_item_exist_int(L,item_index)){
        lua_pushinteger(L,item_index+1);
        lua_gettable(L,-2);
        *item_value=lua_tointeger(L,-1);
        lua_pop(L,1);
    }else{
        rtn=-1;
    }

    return rtn;
}

static int aaa_get_num_item_str(lua_State *L, const char *item){
    int index=0;
    if(!aaa_is_item_exist_str(L,item)){
        return -1;
    }
    lua_pushstring(L,item);
    lua_gettable(L,-2);
    while(1){
        if(aaa_is_item_exist_int(L,index)){
            index++;
        }else{
            break;
        }
    }
    lua_pop(L,1);

    return index;
}

static int aaa_get_int_index_item_str(lua_State *L, const char *item, const int index, int *item_value){
    int rtn=0;
    if(!aaa_is_item_exist_str(L,item)){
        return -1;
    }
    lua_pushstring(L,item);
    lua_gettable(L,-2);
    if(aaa_get_int_item_int(L,index,item_value)){
        rtn=-1;
    }
    lua_pop(L,1);

    return rtn;
}

static int aaa_get_adj_cfg(lua_State* L, lua_iq_config_t* lua_iq_config, int chan_id){
    int rtn=0;
    int item_value;
    char item[128];
    char item_value_str[128];
    int i;
    int item_num;

    snprintf(item, sizeof(item),"adj_enable");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.adj_enable=item_value;
    }
    snprintf(item, sizeof(item),"rgb2yuv_style");
    if(!aaa_get_str_item_str(L,item,item_value_str)){
        for(i=0;i<(int)size_of_array(G_img_color_style);i++){
            if(strcmp(item_value_str,G_img_color_style[i].name)==0){
                lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.rgb2yuv_style=G_img_color_style[i].color_style;
                break;
            }
        }
        if(i==size_of_array(G_img_color_style)){
            IFA_ERROR("invalid value(%s) of rgb2yuv_style, options: tv, pc, still, custom, number\n",item_value_str);
            rtn=-1;
        }
    }
	// for img_property item
    snprintf(item, sizeof(item),"img_property");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,"img_property");
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"brightness");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.img_property.brightness=item_value;
        }
        snprintf(item, sizeof(item),"saturation");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.img_property.saturation=item_value;
        }
        snprintf(item, sizeof(item),"hue");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.img_property.hue=item_value;
        }
		// for contrast_config
        snprintf(item, sizeof(item),"contrast_config");
        if(aaa_is_item_exist_str(L,item)){
            lua_pushstring(L,item);
            lua_gettable(L,-2);

            snprintf(item, sizeof(item),"mode");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.img_property.contrast_config.mode=item_value;
            }
            snprintf(item, sizeof(item),"strength");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.img_property.contrast_config.strength=item_value;
            }
            lua_pop(L,1);
        }

        lua_pop(L,1);
    }
    snprintf(item, sizeof(item),"sharpen_property");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,"sharpen_property");
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"cfa_noise_level_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.cfa_noise_level_ratio=item_value;
        }
        snprintf(item, sizeof(item),"cfa_extent_regular_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.cfa_extent_regular_ratio=item_value;
        }
        snprintf(item, sizeof(item),"both_max_change_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.both_max_change_ratio=item_value;
        }
        snprintf(item, sizeof(item),"sharpen_CoringidxScale_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.sharpen_CoringidxScale_ratio=item_value;
        }
        snprintf(item, sizeof(item),"sharpen_fractionalBits");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.sharpen_fractionalBits=item_value;
        }
        snprintf(item, sizeof(item),"asf_alpha_max_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.asf_alpha_max_ratio=item_value;
        }
        snprintf(item, sizeof(item),"asf_level_str_adj_str_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.asf_level_str_adj_str_ratio=item_value;
        }
        snprintf(item, sizeof(item),"asf_directional_decide_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.asf_directional_decide_ratio=item_value;
        }
        snprintf(item, sizeof(item),"final_sharpen_fir_specify_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.final_sharpen_fir_specify_ratio=item_value;
        }
        snprintf(item, sizeof(item),"final_sharpen_fir_str_dir_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.final_sharpen_fir_str_dir_ratio=item_value;
        }
        snprintf(item, sizeof(item),"final_sharpen_fir_str_iso_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.final_sharpen_fir_str_iso_ratio=item_value;
        }
        snprintf(item, sizeof(item),"final_sharpen_sacle_coring_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.sharpen_property.final_sharpen_sacle_coring_ratio=item_value;
        }

        lua_pop(L,1);
    }
    snprintf(item, sizeof(item),"mctf_property");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,"mctf_property");
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"mctf_alpha_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.mctf_property.mctf_alpha_ratio=item_value;
        }
        snprintf(item, sizeof(item),"mctf_threshold_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.mctf_property.mctf_threshold_ratio=item_value;
        }
        snprintf(item, sizeof(item),"mctf_adv_iso_noise_level_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.mctf_property.mctf_adv_iso_noise_level_ratio=item_value;
        }
        snprintf(item, sizeof(item),"mctf_temporal_max_change_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.mctf_property.mctf_temporal_max_change_ratio=item_value;
        }
        snprintf(item, sizeof(item),"motion_detect_noise_base_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.mctf_property.motion_detect_noise_base_ratio=item_value;
        }

        lua_pop(L,1);
    }
    snprintf(item, sizeof(item),"contrast_enhancement_input_table_cntl");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,"contrast_enhancement_input_table_cntl");
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"mode");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.input_table_cntl.mode=item_value;
        }
        snprintf(item, sizeof(item),"input_strength");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.input_table_cntl.input_str=item_value;
        }
        snprintf(item, sizeof(item),"input_table");
        item_num=aaa_get_num_item_str(L,item);
        if(item_num<=(int)IK_CE_INPUT_TABLE_SIZE){
            G_input_table_num=item_num;
            for(i=0;i<item_num;i++){
                aaa_get_int_index_item_str(L,item,i,&item_value);
                lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.input_table_cntl.input_table[i]=item_value;
            }
        }else{
            IFA_ERROR("the number(%d) of input_table is too larger(%d)\n",item_num,IK_CE_INPUT_TABLE_SIZE);
            rtn=-1;
        }

        lua_pop(L,1);
    }
    snprintf(item, sizeof(item),"contrast_enhancement_output_table_cntl");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,"contrast_enhancement_output_table_cntl");
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"mode");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.output_table_cntl.mode=item_value;
        }
        snprintf(item, sizeof(item),"output_strength");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.output_table_cntl.output_str=item_value;
        }
        snprintf(item, sizeof(item),"output_table");
        item_num=aaa_get_num_item_str(L,item);
        if(item_num<=(int)IK_CE_OUTPUT_TABLE_SIZE){
            G_output_table_num=item_num;
            for(i=0;i<item_num;i++){
                aaa_get_int_index_item_str(L,item,i,&item_value);
                lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.output_table_cntl.output_table[i]=item_value;
            }
        }else{
            IFA_ERROR("the number(%d) of output_table is too larger(%d)\n",item_num,IK_CE_OUTPUT_TABLE_SIZE);
            rtn=-1;
        }

        lua_pop(L,1);
    }
    snprintf(item, sizeof(item),"contrast_enhancement_boost_table_cntl");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,"contrast_enhancement_boost_table_cntl");
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"mode");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.boost_table_cntl.mode=item_value;
        }
        snprintf(item, sizeof(item),"boost_strength");
        item_num=aaa_get_num_item_str(L,item);
        if(item_num<=CE_BOOST_STR_SIZE){
            G_boost_str_num=item_num;
            for(i=0;i<item_num;i++){
                aaa_get_int_index_item_str(L,item,i,&item_value);
                lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.boost_table_cntl.boost_str[i]=item_value;
            }
        }else{
            IFA_ERROR("the number(%d) of input_table is too larger(%d)\n",item_num,CE_BOOST_STR_SIZE);
			rtn=-1;
        }
        snprintf(item, sizeof(item),"boost_table");
        item_num=aaa_get_num_item_str(L,item);
        if(item_num<=(int)IK_CE_BOOST_TABLE_SIZE){
            G_boost_table_num=item_num;
            for(i=0;i<item_num;i++){
                aaa_get_int_index_item_str(L,item,i,&item_value);
                lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.boost_table_cntl.boost_table[i]=item_value;
            }
        }else{
            IFA_ERROR("the number(%d) of boost_table is too larger(%d)\n",item_num,IK_CE_BOOST_TABLE_SIZE);
            rtn=-1;
        }

        lua_pop(L,1);
    }

	snprintf(item, sizeof(item),"gain_based_ce_boost_config");
	if(aaa_is_item_exist_str(L,item)){
		lua_pushstring(L,"gain_based_ce_boost_config");
		lua_gettable(L,-2);

		snprintf(item, sizeof(item),"mode");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.gain_based_ce_boost_cntl.mode=item_value;
		}
		snprintf(item, sizeof(item),"boost_strength_table");
		item_num=aaa_get_num_item_str(L,item);
		if(item_num == (ADJ_MAX_ENTRY_NUM * CE_BOOST_STR_SIZE)){
			for(i=0;i<item_num;i++){
				aaa_get_int_index_item_str(L,item,i,&item_value);
				lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.gain_based_ce_boost_cntl.\
					boost_str_table[i/CE_BOOST_STR_SIZE].boost_str[i%CE_BOOST_STR_SIZE]=item_value;
			}
		}else{
			IFA_ERROR("the number(%d) of gain_base_boost_str table need to equal to (%d)\n",item_num,(ADJ_MAX_ENTRY_NUM * CE_BOOST_STR_SIZE));
			rtn=-1;
		}

		lua_pop(L,1);
	}

	snprintf(item, sizeof(item),"defog_strength_cntl");
	if(aaa_is_item_exist_str(L,item)){
		lua_pushstring(L,"defog_strength_cntl");
		lua_gettable(L,-2);
		snprintf(item, sizeof(item),"mode");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.defog_str_cntl.mode=item_value;
		}
		snprintf(item, sizeof(item),"defog_strength");
		item_num=aaa_get_num_item_str(L,item);
		if(item_num<=DEFOG_STR_SIZE){
			G_defog_str_num=item_num;
			for(i=0;i<item_num;i++){
				aaa_get_int_index_item_str(L,item,i,&item_value);
				lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.defog_str_cntl.defog_str[i]=item_value;
			}
		}else{
			IFA_ERROR("the number(%d) of defog_str_size is too larger(%d)\n",item_num,DEFOG_STR_SIZE);
			rtn=-1;
		}
		lua_pop(L,1);
	}

	snprintf(item, sizeof(item),"contrast_enhancement_input_output_config");
	if(aaa_is_item_exist_str(L,item)){
		lua_pushstring(L,"contrast_enhancement_input_output_config");
		lua_gettable(L,-2);
		snprintf(item, sizeof(item),"ce_gamma");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.ce_io_cfg.gma=item_value;
		}
		snprintf(item, sizeof(item),"ce_offset");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.ce_io_cfg.offset=item_value;
		}
		snprintf(item, sizeof(item),"tml_base_scale");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.ce_io_cfg.tml_base_scale=item_value;
		}
		snprintf(item, sizeof(item),"tml_offset");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.ce_io_cfg.tml_offset=item_value;
		}

		lua_pop(L,1);
	}

    snprintf(item, sizeof(item),"blackwhite_mode");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.bw_mode=item_value;
    }
    snprintf(item, sizeof(item),"sharpen_strength_level");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.shp_str_level=item_value;
    }
    snprintf(item, sizeof(item),"mctf_strength_level");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.mctf_str_level=item_value;
    }
    snprintf(item, sizeof(item),"whitebalance_ratio");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"whitebalance_r_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.wb_ratio.wb_r_ratio=item_value;
        }
        snprintf(item, sizeof(item),"whitebalance_b_ratio");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.wb_ratio.wb_b_ratio=item_value;
        }

        lua_pop(L,1);
    }
    snprintf(item, sizeof(item),"group_aaa_config");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"awb_mode");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.group_aaa_cfg.group_awb_mode=item_value;
        }
        snprintf(item, sizeof(item),"compensation_mode");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.group_aaa_cfg.comp_mode=item_value;
        }
        snprintf(item, sizeof(item),"static_compensation_wb_r_gain");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.group_aaa_cfg.static_comp_wb_gain.r_gain=item_value;
        }
        snprintf(item, sizeof(item),"static_compensation_wb_g_gain");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.group_aaa_cfg.static_comp_wb_gain.g_gain=item_value;
        }
        snprintf(item, sizeof(item),"static_compensation_wb_b_gain");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_adj_stuff.group_aaa_cfg.static_comp_wb_gain.b_gain=item_value;
        }

        lua_pop(L,1);
    }

    return rtn;
}

static int aaa_get_awb_cfg(lua_State* L, lua_iq_config_t* lua_iq_config, int chan_id){
    int rtn=0;
    int item_value;
    char item[128];
    char item_value_str[128];
    int i;

	lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.pre_awb_log_level= lua_iq_config->iq_cfg[chan_id].debug_log_level;
    snprintf(item, sizeof(item),"awb_enable");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_enable=item_value;
    }
    snprintf(item, sizeof(item),"awb_environment");
    if(!aaa_get_str_item_str(L,item,item_value_str)){
        for(i=0;i<(int)size_of_array(G_awb_envi);i++){
            if(strcmp(item_value_str,G_awb_envi[i].name)==0){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_env=G_awb_envi[i].awb_envi;
                break;
            }
        }
        if(i==size_of_array(G_awb_envi)){
            IFA_ERROR("invalid value(%s) of awb_env, options: indoor, incandescent, d4000, d5000, sunny, cloudy, flash, fluorescent,fluorescent_h, underwater, custom, outdoor, automatic, number\n",item_value_str);
            rtn=-1;
        }
    }
    snprintf(item, sizeof(item),"awb_mode");
    if(!aaa_get_str_item_str(L,item,item_value_str)){
        for(i=0;i<(int)size_of_array(G_awb_ctl_mode);i++){
            if(strcmp(item_value_str,G_awb_ctl_mode[i].name)==0){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_mode=G_awb_ctl_mode[i].awb_mode;
                break;
            }
        }
        if(i==size_of_array(G_awb_ctl_mode)){
            IFA_ERROR("invalid value(%s) of awb_mode, options: automatic, incandescent, d4000, d5000, sunny, cloudy, flash, fluorescent, fluorescent_h, underwater, custom, outdoor, number\n",item_value_str);
            rtn=-1;
        }
    }
    snprintf(item, sizeof(item),"awb_method");
    if(!aaa_get_str_item_str(L,item,item_value_str)){
        for(i=0;i<(int)size_of_array(G_awb_work_method);i++){
            if(strcmp(item_value_str,G_awb_work_method[i].name)==0){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_method=G_awb_work_method[i].work_method;
                break;
            }
        }
        if(i==size_of_array(G_awb_work_method)){
            IFA_ERROR("invalid value(%s) of awb_method, options: normal, manual, grey_world, method_number\n",item_value_str);
            rtn=-1;
        }
    }
    snprintf(item, sizeof(item),"awb_failure_remedy");
    if(!aaa_get_str_item_str(L,item,item_value_str)){
        for(i=0;i<(int)size_of_array(G_awb_fail_remedy);i++){
            if(strcmp(item_value_str,G_awb_fail_remedy[i].name)==0){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_failure_remedy=G_awb_fail_remedy[i].fail_remedy;
                break;
            }
        }
        if(i==size_of_array(G_awb_fail_remedy)){
            IFA_ERROR("invalid value(%s) of awb_failure_remedy, options: fail_do_nothing, const_gain, fail_number\n",item_value_str);
            rtn=-1;
        }
    }
    snprintf(item, sizeof(item),"awb_speed");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_speed=item_value;
    }
    snprintf(item, sizeof(item),"custom_gain");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"r_gain");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.cus_gain.r_gain=item_value;
        }
        snprintf(item, sizeof(item),"g_gain");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.cus_gain.g_gain=item_value;
        }
        snprintf(item, sizeof(item),"b_gain");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.cus_gain.b_gain=item_value;
        }
        lua_pop(L,1);
    }
    snprintf(item, sizeof(item),"awb_calibration_infomation");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"awb_calibration_thre_r");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_thre_r=item_value;
        }
        snprintf(item, sizeof(item),"awb_calibration_thre_b");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_thre_b=item_value;
        }
        snprintf(item, sizeof(item),"awb_calibration_shift_org_gain_0");
        if(aaa_is_item_exist_str(L,item)){
            lua_pushstring(L,item);
            lua_gettable(L,-2);

            snprintf(item, sizeof(item),"r_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[0].r_gain=item_value;
            }
            snprintf(item, sizeof(item),"g_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[0].g_gain=item_value;
            }
            snprintf(item, sizeof(item),"b_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[0].b_gain=item_value;
            }

            lua_pop(L,1);
        }
        snprintf(item, sizeof(item),"awb_calibration_shift_org_gain_1");
        if(aaa_is_item_exist_str(L,item)){
            lua_pushstring(L,item);
            lua_gettable(L,-2);

            snprintf(item, sizeof(item),"r_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[1].r_gain=item_value;
            }
            snprintf(item, sizeof(item),"g_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[1].g_gain=item_value;
            }
            snprintf(item, sizeof(item),"b_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[1].b_gain=item_value;
            }

            lua_pop(L,1);
        }
        snprintf(item, sizeof(item),"awb_calibration_shift_ref_gain_0");
        if(aaa_is_item_exist_str(L,item)){
            lua_pushstring(L,item);
            lua_gettable(L,-2);

            snprintf(item, sizeof(item),"r_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[0].r_gain=item_value;
            }
            snprintf(item, sizeof(item),"g_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[0].g_gain=item_value;
            }
            snprintf(item, sizeof(item),"b_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[0].b_gain=item_value;
            }

            lua_pop(L,1);
        }
        snprintf(item, sizeof(item),"awb_calibration_shift_ref_gain_1");
        if(aaa_is_item_exist_str(L,item)){
            lua_pushstring(L,item);
            lua_gettable(L,-2);

            snprintf(item, sizeof(item),"r_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[1].r_gain=item_value;
            }
            snprintf(item, sizeof(item),"g_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[1].g_gain=item_value;
            }
            snprintf(item, sizeof(item),"b_gain");
            if(!aaa_get_int_item_str(L,item,&item_value)){
                lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[1].b_gain=item_value;
            }

            lua_pop(L,1);
        }

        lua_pop(L,1);
    }


    snprintf(item, sizeof(item),"awb_meter_roi");
    int item_num=aaa_get_num_item_str(L,item);
    if(item_num<=MAX_AWB_TILE_NUM){
        G_awb_meter_roi_num=item_num;
        for(i=0;i<item_num;++i){
            aaa_get_int_index_item_str(L,item,i,&item_value);
			lua_iq_config->iq_cfg[chan_id].lua_awb_cfg.api_awb_stuff.awb_roi[i]=item_value;
        }
    }else{
		IFA_ERROR("the number(%d) of awb meter roi table is too larger(%d)\n",item_num,MAX_AWB_TILE_NUM);
        rtn=-1;
    }

    return rtn;
}

static int aaa_get_ae_cfg(lua_State* L, lua_iq_config_t* lua_iq_config, int chan_id){
    int rtn=0;
    int item_value;
    char item[128];
    int i;
    int item_num;

	lua_iq_config->iq_cfg[chan_id].lua_ae_cfg.pre_ae_log_level = lua_iq_config->iq_cfg[chan_id].debug_log_level;
    snprintf(item, sizeof(item),"ae_enable");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_ae_cfg.api_ae_stuff.ae_enable=item_value;
    }
    snprintf(item, sizeof(item),"ae_meter_config");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);

        snprintf(item, sizeof(item),"mode");
        if(!aaa_get_int_item_str(L,item,&item_value)){
            lua_iq_config->iq_cfg[chan_id].lua_ae_cfg.api_ae_stuff.ae_meter_cfg.mode=item_value;
        }
        snprintf(item, sizeof(item),"meter_roi");
        item_num=aaa_get_num_item_str(L,item);
        if(item_num<=MAX_AE_TILE_NUM){
            G_meter_roi_num=item_num;
            for(i=0;i<item_num;++i){
                aaa_get_int_index_item_str(L,item,i,&item_value);
				lua_iq_config->iq_cfg[chan_id].lua_ae_cfg.api_ae_stuff.ae_meter_cfg.meter_roi[i]=item_value;
            }
        }else{
			IFA_ERROR("the number(%d) of meter roi table is too larger(%d)\n",item_num,MAX_AE_TILE_NUM);
            rtn=-1;
        }
        lua_pop(L,1);
    }
    snprintf(item, sizeof(item),"ae_speed_level");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_ae_cfg.api_ae_stuff.ae_speed_level=item_value;
    }
    snprintf(item, sizeof(item),"ae_auto_knee");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_ae_cfg.api_ae_stuff.ae_auto_knee=item_value;
    }
    snprintf(item, sizeof(item),"ae_target_ratio");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_ae_cfg.api_ae_stuff.ae_target_ratio=item_value;
    }
    snprintf(item, sizeof(item),"ae_expo_ratio_first");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].lua_ae_cfg.api_ae_stuff.ae_expo_ratio_first=item_value;
    }

    return rtn;
}

static int aaa_get_chan_cfg(lua_State* L, lua_iq_config_t* lua_iq_config, int chan_id)
{
	int rtn=0;
    int item_value;
    char item[128];
    char item_str[128];
	// for adj mode and path
	snprintf(item, sizeof(item),"load_adj_data_mode");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].load_adj_data_mode=item_value;
    }
	snprintf(item, sizeof(item),"adj_param_binary_file_name");
    if(!aaa_get_str_item_str(L,item,item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].adj_path,item_str,strlen(item_str)+1);
    }
	// for aeb mode and path
	snprintf(item, sizeof(item),"load_aeb_data_mode");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].load_aeb_data_mode=item_value;
    }
	snprintf(item, sizeof(item),"aeb_param_binary_file_name");
    if(!aaa_get_str_item_str(L,item,item_str)){
        memcpy(lua_iq_config->iq_cfg[chan_id].aeb_path,item_str,strlen(item_str)+1);
    }
	// for cc_3d mode and path
	snprintf(item, sizeof(item), "load_cc_3d_data_mode");
	if(!aaa_get_int_item_str(L, item, &item_value)){
		lua_iq_config->iq_cfg[chan_id].load_cc_3d_data_mode = item_value;
	}
	snprintf(item, sizeof(item), "cc_3d_01_binary_file_name");
	if(!aaa_get_str_item_str(L, item, item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].cc_3d_path[0], item_str, strlen(item_str)+1);
	}
	snprintf(item, sizeof(item), "cc_3d_02_binary_file_name");
	if(!aaa_get_str_item_str(L, item, item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].cc_3d_path[1], item_str, strlen(item_str)+1);
	}
	snprintf(item, sizeof(item), "cc_3d_03_binary_file_name");
	if(!aaa_get_str_item_str(L, item, item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].cc_3d_path[2], item_str, strlen(item_str)+1);
	}
	snprintf(item, sizeof(item), "cc_3d_04_binary_file_name");
	if(!aaa_get_str_item_str(L, item, item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].cc_3d_path[3], item_str, strlen(item_str)+1);
	}
	// for awb_cali mode and path
	snprintf(item, sizeof(item),"load_awb_calibration_load_mode");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].load_awb_cali_load_mode=item_value;
    }
	snprintf(item, sizeof(item),"awb_calibration_low_ct_binary_file_name");
    if(!aaa_get_str_item_str(L,item,item_str)){
        memcpy(lua_iq_config->iq_cfg[chan_id].awb_cali_low_ct_path,item_str,strlen(item_str)+1);
    }
	snprintf(item, sizeof(item),"awb_calibration_high_ct_binary_file_name");
    if(!aaa_get_str_item_str(L,item,item_str)){
        memcpy(lua_iq_config->iq_cfg[chan_id].awb_cali_high_ct_path,item_str,strlen(item_str)+1);
    }
	// for bpc_cali mode and path
	snprintf(item, sizeof(item),"load_sbp_calibration_load_mode");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].load_bpc_cali_load_mode=item_value;
    }
	snprintf(item, sizeof(item),"sbp_calibration_binary_file_name");
    if(!aaa_get_str_item_str(L,item,item_str)){
        memcpy(lua_iq_config->iq_cfg[chan_id].bpc_cali_path,item_str,strlen(item_str)+1);
    }
	// for vignette_cali mode and path
	snprintf(item, sizeof(item),"load_vignette_calibration_load_mode");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].load_vignette_cali_load_mode=item_value;
    }
	snprintf(item, sizeof(item),"vignette_calibration_low_ct_binary_file_name");
    if(!aaa_get_str_item_str(L,item,item_str)){
        memcpy(lua_iq_config->iq_cfg[chan_id].vignette_cali_low_ct_path,item_str,strlen(item_str)+1);
    }
	snprintf(item, sizeof(item),"vignette_calibration_high_ct_binary_file_name");
    if(!aaa_get_str_item_str(L,item,item_str)){
        memcpy(lua_iq_config->iq_cfg[chan_id].vignette_cali_high_ct_path,item_str,strlen(item_str)+1);
    }
	// for ca_cali mode and path
	snprintf(item, sizeof(item),"load_ca_calibration_load_mode");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].load_ca_cali_load_mode=item_value;
    }
	snprintf(item, sizeof(item),"ca_calibration_binary_file_name");
    if(!aaa_get_str_item_str(L,item,item_str)){
        memcpy(lua_iq_config->iq_cfg[chan_id].ca_cali_path,item_str,strlen(item_str)+1);
    }
	snprintf(item, sizeof(item),"ca_calibration_compensation_ratio");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].ca_cali_compensation_ratio=item_value;
	}
	// for aisp_nn mode and path
	snprintf(item, sizeof(item),"load_aisp_nn_load_mode");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].load_aisp_nn_data_mode =item_value;
	}
	snprintf(item, sizeof(item),"aisp_nn_binary_file_name");
	if(!aaa_get_str_item_str(L,item,item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].aisp_nn_path,item_str,strlen(item_str)+1);
	}
	// for aisp_key mode and path
	snprintf(item, sizeof(item),"load_aisp_key_load_mode");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].load_aisp_key_data_mode=item_value;
	}
	snprintf(item, sizeof(item),"aisp_key_binary_file_name");
	if(!aaa_get_str_item_str(L,item,item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].aisp_key_path,item_str,strlen(item_str)+1);
	}
	// for aisp_digest mode and path
	snprintf(item, sizeof(item),"load_aisp_digest_load_mode");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].load_aisp_digest_data_mode=item_value;
	}
	snprintf(item, sizeof(item),"aisp_digest_binary_file_name");
	if(!aaa_get_str_item_str(L,item,item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].aisp_digest_path,item_str,strlen(item_str)+1);
	}
	// for aisp CERT mode and path
	snprintf(item, sizeof(item),"load_aisp_cert_load_mode");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].load_aisp_cert_data_mode=item_value;
	}
	snprintf(item, sizeof(item),"aisp_cert_binary_file_name");
	if(!aaa_get_str_item_str(L,item,item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].aisp_cert_path,item_str,strlen(item_str)+1);
	}
    // for aisp config file
	snprintf(item, sizeof(item),"load_aisp_config_mode");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].load_aisp_config_mode=item_value;
	}
	snprintf(item, sizeof(item),"aisp_config_file_name");
	if(!aaa_get_str_item_str(L,item,item_str)){
		memcpy(lua_iq_config->iq_cfg[chan_id].aisp_config_path,item_str,strlen(item_str)+1);
	}
	// use default config or not
    snprintf(item, sizeof(item),"use_amba_default_aaa_config");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].use_amba_default_aaa_cfg=item_value;
    }
	snprintf(item, sizeof(item),"debug_log_level");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].debug_log_level=item_value;
    }
	snprintf(item, sizeof(item),"slow_shutter_ctrl");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].slow_shutter_ctrl=item_value;
    }
	snprintf(item, sizeof(item),"ir_proc_day_night_switch_enable");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].ir_proc_day_night_switch_enable=item_value;
    }
	snprintf(item, sizeof(item),"ir_proc_shield_warning_enable");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].ir_proc_shield_warning_enable=item_value;
    }
	snprintf(item, sizeof(item),"ir_led_ctrl_enable");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].ir_led_ctrl_enable=item_value;
    }
	snprintf(item, sizeof(item),"ir_proc_als_mode");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].ir_proc_als_mode=item_value;
	}
	snprintf(item, sizeof(item),"ir_proc_rgbir_config");
	if(aaa_is_item_exist_str(L,item)){
		lua_pushstring(L,item);
		lua_gettable(L,-2);

		snprintf(item, sizeof(item),"rgbir_day_to_night_threshold");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_day_to_night_threshold=item_value;
		}
		snprintf(item, sizeof(item),"rgbir_night_to_day_threshold");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_night_to_day_threshold=item_value;
		}
		snprintf(item, sizeof(item),"rgbir_day_to_night_sensitivity");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_day_to_night_sensitivity=item_value;
		}
		snprintf(item, sizeof(item),"rgbir_night_to_day_sensitivity");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgbir_cfg.rgbir_night_to_day_sensitivity=item_value;
		}
		lua_pop(L,1);
	}
	snprintf(item, sizeof(item),"ir_proc_rgb_config");
	if(aaa_is_item_exist_str(L,item)){
		lua_pushstring(L,item);
		lua_gettable(L,-2);

		snprintf(item, sizeof(item),"rgb_vis_ratio");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_vis_ratio=item_value;
		}
		snprintf(item, sizeof(item),"rgb_ir_mul_ratio");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_ir_mul_ratio=item_value;
		}
		snprintf(item, sizeof(item),"rgb_day_to_night_threshold_r");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_day_to_night_threshold_r=item_value;
		}
		snprintf(item, sizeof(item),"rgb_day_to_night_threshold_b");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_day_to_night_threshold_b=item_value;
		}
		snprintf(item, sizeof(item),"rgb_night_to_day_threshold_r");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_night_to_day_threshold_r=item_value;
		}
		snprintf(item, sizeof(item),"rgb_night_to_day_threshold_b");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_night_to_day_threshold_b=item_value;
		}
		snprintf(item, sizeof(item),"rgb_day_to_night_sensitivity");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_day_to_night_sensitivity=item_value;
		}
		snprintf(item, sizeof(item),"rgb_night_to_day_sensitivity");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_night_to_day_sensitivity=item_value;
		}
		snprintf(item, sizeof(item),"rgb_normalize_unit_r");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_normalize_unit_r=item_value;
		}
		snprintf(item, sizeof(item),"rgb_normalize_unit_b");
		if(!aaa_get_int_item_str(L,item,&item_value)){
			lua_iq_config->iq_cfg[chan_id].lua_ir_proc_rgb_cfg.rgb_normalize_unit_b=item_value;
		}
		lua_pop(L,1);
	}
	snprintf(item, sizeof(item),"light_intensity_base");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].light_intensity_base=item_value;
	}
	snprintf(item, sizeof(item),"light_intensity_strength");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].light_intensity_strength=item_value;
	}
	snprintf(item, sizeof(item),"ir_switch_master_chan_id");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->iq_cfg[chan_id].ir_switch_master_id = item_value;
	}
	snprintf(item, sizeof(item),"dc_iris_ctrl");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->iq_cfg[chan_id].dc_iris_ctrl=item_value;
    }
	// for adj stuff config
	snprintf(item, sizeof(item),"image_adjustment_config");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);

        if(aaa_get_adj_cfg(L,lua_iq_config,chan_id)){
			IFA_ERROR("get adj_stuff config error\n");
			rtn=-1;
		}
        lua_pop(L,1);
    }
	// for awb stuff config
	snprintf(item, sizeof(item),"awb_config");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);

        if(aaa_get_awb_cfg(L,lua_iq_config,chan_id)){
			IFA_ERROR("get awb_cfg config error\n");
			rtn=-1;
		}
        lua_pop(L,1);
    }
	// for ae stuff config
    snprintf(item, sizeof(item),"ae_config");
    if(aaa_is_item_exist_str(L,item)){
        lua_pushstring(L,item);
        lua_gettable(L,-2);

        if(aaa_get_ae_cfg(L,lua_iq_config,chan_id)){
			IFA_ERROR("get ae_cfg config error\n");
			rtn=-1;
		}
        lua_pop(L,1);
    }

	return rtn;
}

int parser_iq_config(const char *lua_file, lua_iq_config_t* lua_iq_config,int chan_num)
{
	int rtn=0;
	char item[128];
	char item_value_str[128];
	int item_value;
	int i;
    lua_State* L=NULL;
    if((lua_file==NULL) || (lua_iq_config==NULL)){
        IFA_ERROR("some params is NULL\n");
        return -1;
    }
	// init lua
    L=luaL_newstate();
    if(!L){
        IFA_ERROR("fail to alloc lua state\n");
        return -1;
    }
    if(luaL_loadfile(L,lua_file) || lua_pcall(L,0,0,0)){
        IFA_ERROR("lua error msg is %s\n",lua_tostring(L,-1));
        return -1;
    }
	// basic information
	lua_getglobal(L,"global");
    if(lua_isnil(L,-1)){
        IFA_ERROR("invalid aaa config file\n");
        rtn=-1;
        goto EXIT;
    }
	snprintf(item, sizeof(item),"version");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        G_version=item_value;
		lua_iq_config->lua_version = item_value;
    }
    else {
        IFA_ERROR("item(%s) doesn't exist\n",item);
        rtn=-1;
    }
	snprintf(item, sizeof(item),"mod");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        G_mod=item_value;
		lua_iq_config->lua_mod = item_value;
    }
    else {
        IFA_ERROR("item(%s) doesn't exist\n",item);
        rtn=-1;
    }
	snprintf(item, sizeof(item),"amage_server_enable");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->amage_server_enable = item_value;
    }
    else {
        IFA_ERROR("item(%s) doesn't exist\n",item);
        rtn=-1;
    }
	snprintf(item, sizeof(item),"preload_enable");
    if(!aaa_get_int_item_str(L,item,&item_value)){
        lua_iq_config->preload_enable=item_value;
    }
    else {
        IFA_ERROR("item(%s) doesn't exist\n",item);
    }
	snprintf(item, sizeof(item),"ir_proc_enable");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->ir_proc_enable=item_value;
	}
	else {
		IFA_ERROR("item(%s) doesn't exist\n",item);
	}
	snprintf(item, sizeof(item),"statis_zero_copy_enable");
	if(!aaa_get_int_item_str(L,item,&item_value)){
		lua_iq_config->statis_zero_copy_enable=item_value;
	}
	else {
		IFA_ERROR("item(%s) doesn't exist\n",item);
	}
	// parse parameters for channels
	for(i=0;i<chan_num;i++){
		snprintf(item_value_str,sizeof(item_value_str),"channel_%d",i);
		lua_getglobal(L,item_value_str);
		if(lua_isnil(L,-1)){
			lua_iq_config->iq_cfg[i].use_amba_default_aaa_cfg=1;
			lua_iq_config->iq_cfg[i].load_awb_cali_load_mode=0;
			lua_iq_config->iq_cfg[i].load_bpc_cali_load_mode=0;
			lua_iq_config->iq_cfg[i].load_vignette_cali_load_mode=0;
			lua_iq_config->iq_cfg[i].load_ca_cali_load_mode=0;
			continue;
		}
		if(aaa_get_chan_cfg(L,lua_iq_config,i)){
			IFA_ERROR("get chan config error\n");
			rtn=-1;
			goto EXIT;
		}
	}
EXIT:
	lua_close(L);
	return rtn;
}

int write_algo_config_to_file(ae_config_t* p_ae_cfg, awb_config_t* p_awb_cfg, api_adj_stuff_t* p_adj_cfg, const char *lua_file)
{
	if(p_ae_cfg == NULL || p_awb_cfg == NULL || p_adj_cfg == NULL){
		IFA_ERROR("write_algo_config_to_file input error\n");
		return -1;
	}
	int std_out = 0;// control output to console or not
	int i,j;
	FILE *file_out = NULL;
	FILE *out = NULL;
	if(lua_file == NULL){
		std_out=1;
	}
	else{
		file_out = fopen(lua_file,"w");
		if(file_out == NULL){
			IFA_ERROR("open lua file(%s) error, output to console\n",lua_file);
			std_out = 1;
		}
	}
	out = std_out ? stdout : file_out;
	// start to write adj config
	fprintf(out, "\timage_adjustment_config = {\n");
	fprintf(out, "\t\tadj_enable = %d,\n",p_adj_cfg->adj_enable);
	for(i=0;i<(int)size_of_array(G_img_color_style);i++){
		if(G_img_color_style[i].color_style == p_adj_cfg->rgb2yuv_style){
			fprintf(out, "\t\trgb2yuv_style = \"%s\",\n",G_img_color_style[i].name);
			break;
		}
	}
	fprintf(out,  "\t\timg_property = {\n");
	fprintf(out, "\t\t\tbrightness = %d,\n",p_adj_cfg->img_property.brightness);
	fprintf(out, "\t\t\tsaturation = %d,\n",p_adj_cfg->img_property.saturation);
	fprintf(out, "\t\t\thue = %d,\n",p_adj_cfg->img_property.hue);
	fprintf(out, "\t\t\tcontrast_config = {\n");
	fprintf(out, "\t\t\t\tmode = %d,\n",p_adj_cfg->img_property.contrast_config.mode);
	fprintf(out, "\t\t\t\tstrength = %d,\n",p_adj_cfg->img_property.contrast_config.strength);
	fprintf(out, "\t\t\t},\n");
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tsharpen_property = {\n");
	fprintf(out, "\t\t\tcfa_noise_level_ratio = %d,\n",p_adj_cfg->sharpen_property.cfa_noise_level_ratio);
	fprintf(out, "\t\t\tcfa_extent_regular_ratio = %d,\n",p_adj_cfg->sharpen_property.cfa_extent_regular_ratio);
	fprintf(out, "\t\t\tboth_max_change_ratio = %d,\n",p_adj_cfg->sharpen_property.both_max_change_ratio);
	fprintf(out, "\t\t\tsharpen_CoringidxScale_ratio = %d,\n",p_adj_cfg->sharpen_property.sharpen_CoringidxScale_ratio);
	fprintf(out, "\t\t\tsharpen_fractionalBits = %d,\n",p_adj_cfg->sharpen_property.sharpen_fractionalBits);
	fprintf(out, "\t\t\tasf_alpha_max_ratio = %d,\n",p_adj_cfg->sharpen_property.asf_alpha_max_ratio);
	fprintf(out, "\t\t\tasf_level_str_adj_str_ratio = %d,\n",p_adj_cfg->sharpen_property.asf_level_str_adj_str_ratio);
	fprintf(out, "\t\t\tasf_directional_decide_ratio = %d,\n",p_adj_cfg->sharpen_property.asf_directional_decide_ratio);
	fprintf(out, "\t\t\tfinal_sharpen_fir_specify_ratio = %d,\n",p_adj_cfg->sharpen_property.final_sharpen_fir_specify_ratio);
	fprintf(out, "\t\t\tfinal_sharpen_fir_str_dir_ratio = %d,\n",p_adj_cfg->sharpen_property.final_sharpen_fir_str_dir_ratio);
	fprintf(out, "\t\t\tfinal_sharpen_fir_str_iso_ratio = %d,\n",p_adj_cfg->sharpen_property.final_sharpen_fir_str_iso_ratio);
	fprintf(out, "\t\t\tfinal_sharpen_sacle_coring_ratio = %d,\n",p_adj_cfg->sharpen_property.final_sharpen_sacle_coring_ratio);
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tmctf_property = {\n");
	fprintf(out, "\t\t\tmctf_alpha_ratio = %d,\n",p_adj_cfg->mctf_property.mctf_alpha_ratio);
	fprintf(out, "\t\t\tmctf_threshold_ratio = %d,\n",p_adj_cfg->mctf_property.mctf_threshold_ratio);
	fprintf(out, "\t\t\tmctf_adv_iso_noise_level_ratio = %d,\n",p_adj_cfg->mctf_property.mctf_adv_iso_noise_level_ratio);
	fprintf(out, "\t\t\tmctf_temporal_max_change_ratio = %d,\n",p_adj_cfg->mctf_property.mctf_temporal_max_change_ratio);
	fprintf(out, "\t\t\tmotion_detect_noise_base_ratio = %d,\n",p_adj_cfg->mctf_property.motion_detect_noise_base_ratio);
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tcontrast_enhancement_input_table_cntl = {\n");
	fprintf(out, "\t\t\tmode = %d,\n",p_adj_cfg->input_table_cntl.mode);
	if(p_adj_cfg->input_table_cntl.mode == 1){
		fprintf(out, "\t\t\tinput_strength = %d,\n",p_adj_cfg->input_table_cntl.input_str);
	}else{
		fprintf(out, "\t\t\tinput_table = {\n");
		fprintf(out, "\t\t\t\t");
		for(i=0;i<(int)IK_CE_INPUT_TABLE_SIZE;i++){
			if(i > 0 && (i & 0x7) == 0){
				fprintf(out, "\n\t\t\t\t");
			}
			fprintf(out, "%d,",p_adj_cfg->input_table_cntl.input_table[i]);
		}
		fprintf(out, "\n\t\t\t},\n");
	}
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tcontrast_enhancement_output_table_cntl = {\n");
	fprintf(out, "\t\t\tmode = %d,\n",p_adj_cfg->output_table_cntl.mode);
	if(p_adj_cfg->output_table_cntl.mode == 1){
		fprintf(out, "\t\t\toutput_strength = %d,\n",p_adj_cfg->output_table_cntl.output_str);
	}else{
		fprintf(out, "\t\t\toutput_table = {\n");
		fprintf(out, "\t\t\t\t");
		for(i=0;i<(int)IK_CE_OUTPUT_TABLE_SIZE;i++){
			if(i > 0 && (i & 0x7) == 0){
				fprintf(out, "\n\t\t\t\t");
			}
			fprintf(out, "%d,",p_adj_cfg->output_table_cntl.output_table[i]);
		}
		fprintf(out, "\n\t\t\t},\n");
	}
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tcontrast_enhancement_boost_table_cntl = {\n");
	fprintf(out, "\t\t\tmode = %d,\n",p_adj_cfg->boost_table_cntl.mode);
	if(p_adj_cfg->boost_table_cntl.mode == 1){
		fprintf(out, "\t\t\tboost_strength = {\n");
		fprintf(out, "\t\t\t\t");
		for(i=0;i<G_boost_str_num;i++){
			fprintf(out, "%d,",p_adj_cfg->boost_table_cntl.boost_str[i]);
		}
		fprintf(out, "\n\t\t\t},\n");
	}else{
		fprintf(out, "\t\t\tboost_table = {\n");
		fprintf(out, "\t\t\t\t");
		for(i=0;i<(int)IK_CE_BOOST_TABLE_SIZE;i++){
			if(i > 0 && (i & 0x7) == 0){
				fprintf(out, "\n\t\t\t\t");
			}
			fprintf(out, "%d,",p_adj_cfg->boost_table_cntl.boost_table[i]);
		}
		fprintf(out, "\n\t\t\t},\n");
	}
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tgain_based_ce_boost_config = {\n");
	fprintf(out, "\t\t\tmode = %d,\n",p_adj_cfg->gain_based_ce_boost_cntl.mode);
	fprintf(out, "\t\t\tboost_strength_table = {\n");
	for(i=0;i<ADJ_MAX_ENTRY_NUM;i++){
		fprintf(out, "\t\t\t\t");
		for(j=0;j<CE_BOOST_STR_SIZE;j++){
			fprintf(out, "%d,",p_adj_cfg->gain_based_ce_boost_cntl.boost_str_table[i].boost_str[j]);
		}
		fprintf(out, "\n");
	}
	fprintf(out, "\t\t\t},\n");
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tdefog_strength_cntl = {\n");
	fprintf(out, "\t\t\tmode = %d,\n",p_adj_cfg->defog_str_cntl.mode);
	if(p_adj_cfg->defog_str_cntl.mode == 1){
		fprintf(out, "\t\t\tdefog_strength = {\n");
		fprintf(out, "\t\t\t\t");
		for(i=0;i<G_defog_str_num;i++){
			fprintf(out, "%d,",p_adj_cfg->defog_str_cntl.defog_str[i]);
		}
		fprintf(out, "\n\t\t\t},\n");
	}
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tcontrast_enhancement_input_output_config = {\n");
	fprintf(out, "\t\t\tce_gamma = %d,\n",p_adj_cfg->ce_io_cfg.gma);
	fprintf(out, "\t\t\tce_offset = %d,\n",p_adj_cfg->ce_io_cfg.offset);
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t\tblackwhite_mode = %d,\n",p_adj_cfg->bw_mode);
	fprintf(out, "\t\tsharpen_strength_level = %d,\n",p_adj_cfg->shp_str_level);
	fprintf(out, "\t\tmctf_strength_level = %d,\n",p_adj_cfg->mctf_str_level);
	fprintf(out, "\t\twhitebalance_ratio = {\n");
	fprintf(out, "\t\t\twhitebalance_r_ratio = %d,\n",p_adj_cfg->wb_ratio.wb_r_ratio);
	fprintf(out, "\t\t\twhitebalance_b_ratio = %d,\n",p_adj_cfg->wb_ratio.wb_b_ratio);

	fprintf(out, "\t\t},\n");
	fprintf(out, "\t},\n");

	// start to write awb config
	fprintf(out, "\tawb_config = {\n");
	fprintf(out, "\t\tawb_enable = %d,\n",p_awb_cfg->api_awb_stuff.awb_enable);
	for(i=0;i<(int)size_of_array(G_awb_envi);i++){
		if(G_awb_envi[i].awb_envi == p_awb_cfg->api_awb_stuff.awb_env){
			fprintf(out, "\t\tawb_environment = \"%s\",\n",G_awb_envi[i].name);
			break;
		}
	}
	for(i=0;i<(int)size_of_array(G_awb_ctl_mode);i++){
		if((G_awb_ctl_mode[i].awb_mode) == p_awb_cfg->api_awb_stuff.awb_mode){
			fprintf(out, "\t\tawb_mode = \"%s\",\n",G_awb_ctl_mode[i].name);
		}
	}
	for(i=0;i<(int)size_of_array(G_awb_work_method);i++){
		if(G_awb_work_method[i].work_method == p_awb_cfg->api_awb_stuff.awb_method){
			fprintf(out, "\t\tawb_method = \"%s\",\n",G_awb_work_method[i].name);
		}
	}
	for(i=0;i<(int)size_of_array(G_awb_fail_remedy);i++){
		if(G_awb_fail_remedy[i].fail_remedy == p_awb_cfg->api_awb_stuff.awb_failure_remedy){
			fprintf(out, "\t\tawb_failure_remedy = \"%s\",\n",G_awb_fail_remedy[i].name);
		}
	}
	fprintf(out, "\t\tawb_speed = %d,\n",p_awb_cfg->api_awb_stuff.awb_speed);
	fprintf(out, "\t\tcustom_gain = {\n");
	fprintf(out, "\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.cus_gain.r_gain);
	fprintf(out, "\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.cus_gain.g_gain);
	fprintf(out, "\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.cus_gain.b_gain);
	fprintf(out, "\t\t},\n");
	fprintf(out, "\t\tawb_calibration_infomation = {\n");
	fprintf(out, "\t\t\tawb_calibration_thre_r = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_thre_r);
	fprintf(out, "\t\t\tawb_calibration_thre_b = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_thre_b);

	fprintf(out, "\t\t\tawb_calibration_shift_org_gain_0 = {\n");
	fprintf(out, "\t\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[0].r_gain);
	fprintf(out, "\t\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[0].g_gain);
	fprintf(out, "\t\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[0].b_gain);
	fprintf(out, "\t\t\t},\n");

	fprintf(out, "\t\t\tawb_calibration_shift_org_gain_1 = {\n");
	fprintf(out, "\t\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[1].r_gain);
	fprintf(out, "\t\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[1].g_gain);
	fprintf(out, "\t\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_org_gain[1].b_gain);
	fprintf(out, "\t\t\t},\n");

	fprintf(out, "\t\t\tawb_calibration_shift_ref_gain_0 = {\n");
	fprintf(out, "\t\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[0].r_gain);
	fprintf(out, "\t\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[0].g_gain);
	fprintf(out, "\t\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[0].b_gain);
	fprintf(out, "\t\t\t},\n");

	fprintf(out, "\t\t\tawb_calibration_shift_ref_gain_1 = {\n");
	fprintf(out, "\t\t\t\tr_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[1].r_gain);
	fprintf(out, "\t\t\t\tg_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[1].g_gain);
	fprintf(out, "\t\t\t\tb_gain = %d,\n",p_awb_cfg->api_awb_stuff.awb_cali_info.awb_cali_shift_ref_gain[1].b_gain);
	fprintf(out, "\t\t\t},\n");
	fprintf(out, "\t\t},\n");
	fprintf(out, "\t},\n");

	// start to write ae config
	fprintf(out, "\tae_config = {\n");
	fprintf(out, "\t\tae_enable = %d,\n",p_ae_cfg->api_ae_stuff.ae_enable);
	fprintf(out, "\t\tae_speed_level = %d,\n",p_ae_cfg->api_ae_stuff.ae_speed_level);
	fprintf(out, "\t\tae_auto_knee = %d,\n",p_ae_cfg->api_ae_stuff.ae_auto_knee);
	fprintf(out, "\t\tae_target_ratio = %d,\n",p_ae_cfg->api_ae_stuff.ae_target_ratio);
	fprintf(out, "\t\tae_expo_ratio_first = %d,\n",p_ae_cfg->api_ae_stuff.ae_expo_ratio_first);

	fprintf(out, "\t\tae_meter_config = {\n");
	fprintf(out, "\t\t\tmode = %d,\n",p_ae_cfg->api_ae_stuff.ae_meter_cfg.mode);
	if(p_ae_cfg->api_ae_stuff.ae_meter_cfg.mode == AE_CUSTOM_METERING){
		fprintf(out, "\t\t\tmeter_roi = {\n");
		fprintf(out, "\t\t\t\t");
		for(i=0;i<G_meter_roi_num;i++){
			if(i>0 && (i % 12 == 0)){
				fprintf(out, "\n\t\t\t\t");
			}
			fprintf(out, "%d,",p_ae_cfg->api_ae_stuff.ae_meter_cfg.meter_roi[i]);
		}
		fprintf(out, "\n\t\t\t},\n");
	}
	fprintf(out, "\t\t},\n");

	fprintf(out, "\t}\n");

	if(file_out){
		fclose(file_out);
		file_out=NULL;
	}

	return 0;
}

int get_input_table_num(int* input_table_num)
{
	if(input_table_num == NULL)
	{
		printf("input_table_num is null!\n");
		return -1;
	}
	*input_table_num = G_input_table_num;

	return 0;
}

int get_output_table_num(int* output_table_num)
{
	if(output_table_num == NULL)
	{
		printf("output_table_num is null!\n");
		return -1;
	}
	*output_table_num = G_output_table_num;

	return 0;
}

int get_boost_table_num(int* boost_table_num)
{
	if(boost_table_num == NULL)
	{
		printf("boost_table_num is null!\n");
		return -1;
	}
	*boost_table_num = G_boost_table_num;

	return 0;
}