###########################################################
## History:
##    2022/07/07 - [Jing Leng] Create
##
## Copyright (c) 2022 Ambarella International LP
##
## This file and its contents ("Software") are protected by intellectual
## property rights including, without limitation, U.S. and/or foreign
## copyrights. This Software is also the confidential and proprietary
## information of Ambarella International LP and its licensors. You may not use, reproduce,
## disclose, distribute, modify, or otherwise prepare derivative works of this
## Software or any portion thereof except pursuant to a signed license agreement
## or nondisclosure agreement with Ambarella International LP or its authorized affiliates.
## In the absence of such an agreement, you agree to promptly notify and return
## this Software to Ambarella International LP
##
## THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
## INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF NON-INFRINGEMENT,
## MERCHANTABILITY, AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
## IN NO EVENT SHALL AMBARELLA INTERNATIONAL LP OR ITS AFFILIATES BE LIABLE FOR ANY DIRECT,
## INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
## (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
## LOSS OF USE, DATA, OR PROFITS; COMPUTER FAILURE OR MALFUNCTION; OR BUSINESS
## INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
## CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
## ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
## POSSIBILITY OF SUCH DAMAGE.
###########################################################

#DEPS(amba.mk) libimgflow(jobserver): board &&||lua &&??generic-header \
	&&??ambvideo-header &&||libimgalgo &&??ambaimg-header ??ambcavalry-header \
	??libnnctrl ??||libimgnnctrl ??libcavalrymem ??libimg-generic

PACKAGE_NAME = libimgflow
PACKAGE_DEPS = lua generic-header ambvideo-header libimgalgo board ambaimg-header

STRICT=y

ifneq ($(AMBA_SOC), s6lm)
PACKAGE_DEPS += ambcavalry-header libnnctrl
ifneq ($(AMBA_IMG_ARCH), cv2x)
PACKAGE_DEPS += libimgnnctrl libimg-generic
else
PACKAGE_DEPS += libcavalrymem
endif
endif

INSTALL_DATAS_aaa_config = img_${AMBA_IMG_ARCH}/config/*.lua /ambarella/idsp
INSTALL_DATAS_aisp_config = img_${AMBA_IMG_ARCH}/config/aisp/*.lua /ambarella/idsp/aisp
ifeq ($(AMBA_IMG_ARCH), cv2x)
INSTALL_DATAS_cms_config = img_${AMBA_IMG_ARCH}/config/cms/*.lua /ambarella/idsp/cms
endif
#INSTALL_DATAS_data += config/dual_yuv_input_conf/ig.lua

IMG_FLOW_VER_PERFIX = IMG_FLOW
IMG_FLOW_VERSION_FILE = img_${AMBA_IMG_ARCH}/src/img_flow_ver.h
IMG_FLOW_SO_VER_MAJOR  := $(shell awk '/define $(IMG_FLOW_VER_PERFIX)_LIB_MAJOR/{print $$3}' $(IMG_FLOW_VERSION_FILE))
IMG_FLOW_SO_VER_MINOR  := $(shell awk '/define $(IMG_FLOW_VER_PERFIX)_LIB_MINOR/{print $$3}' $(IMG_FLOW_VERSION_FILE))
IMG_FLOW_SO_VER_PATCH  := $(shell awk '/define $(IMG_FLOW_VER_PERFIX)_LIB_PATCH/{print $$3}' $(IMG_FLOW_VERSION_FILE))

IMGFLOW_LIBA_NAME = libimg_flow_${AMBA_IMG_ARCH}.a
LIBSO_NAME = libimg_flow_${AMBA_IMG_ARCH}.so $(IMG_FLOW_SO_VER_MAJOR) $(IMG_FLOW_SO_VER_MINOR) $(IMG_FLOW_SO_VER_PATCH)

IMG_FLOW_NAME = libimg_flow_${AMBA_IMG_ARCH}.so.$(IMG_FLOW_SO_VER_MAJOR).$(IMG_FLOW_SO_VER_MINOR).$(IMG_FLOW_SO_VER_PATCH)

INSTALL_TODIR_pkgconfig = img_${AMBA_IMG_ARCH}/libimgflow.pc /usr/lib/pkgconfig
CFLAGS += -D_GNU_SOURCE
LDFLAGS += -llua

IMGFLOW_LIBA_DEPS = $(DEP_PREFIX)$(libdir)/libimg_algo_${AMBA_IMG_ARCH}.a

ifeq ($(AMBA_SOC), $(filter $(AMBA_SOC), s6lm))
SRCS = $(wildcard img_${AMBA_IMG_ARCH}/src/*.c img_${AMBA_IMG_ARCH}/src/dummy_nnctrl/*.c)
CFLAGS += -Iimg_${AMBA_IMG_ARCH}/src -Iimg_${AMBA_IMG_ARCH}/src/dummy_nnctrl
LDFLAGS += -limg_algo_${AMBA_IMG_ARCH}
else
ifeq ($(AMBA_IMG_ARCH), cv2x)
SRCS = $(wildcard img_${AMBA_IMG_ARCH}/src/*.c img_${AMBA_IMG_ARCH}/src/if_nnctrl/*.c)
CFLAGS += -Iimg_${AMBA_IMG_ARCH}/src -Iimg_${AMBA_IMG_ARCH}/src/if_nnctrl
LDFLAGS += -lnnctrl -lcavalry_mem -limg_algo_${AMBA_IMG_ARCH}
else
SRCS = $(wildcard img_${AMBA_IMG_ARCH}/src/*.c)
CFLAGS += -Iimg_${AMBA_IMG_ARCH}/src
LDFLAGS += -limg_generic_${AMBA_IMG_ARCH} -limg_algo_${AMBA_IMG_ARCH}
IMGFLOW_LIBA_DEPS += $(DEP_PREFIX)$(libdir)/libimg_generic_${AMBA_IMG_ARCH}.a
endif
endif

DOT_CONFIG = $(ENV_CFG_ROOT)/.config
include $(DOT_CONFIG)
ifeq ($(BUILD_AMBARELLA_PACKAGES_IDSP_IMG_FLOW_AMAGE_PRO), y)
ifeq ($(AMBA_IMG_ARCH), cv72)
CFLAGS += -I../img_generic/img_${AMBA_IMG_ARCH}/img_gen_amage_with_json/
CFLAGS += -I../img_generic/img_${AMBA_IMG_ARCH}/
PACKAGE_DEPS += cjson
LDFLAGS += -lcjson -lstdc++
CFLAGS += -DIDSP_IMG_FLOW_AMAGE_PRO
endif
endif

BOARD_CONFIG ?= $(ENV_DEP_ROOT)/usr/include/board/board_config
include $(BOARD_CONFIG)

.PHONY: all clean install

all:
	@echo "Build $(PACKAGE_NAME) Done."

include $(ENV_MAKE_DIR)/inc.app.mk

ifeq ($(AMBA_IMG_ARCH), cv2x)
$(OUT_PATH)/$(IMG_FLOW_NAME): $(DEP_PREFIX)$(libdir)/libimg_algo_${AMBA_IMG_ARCH}.a
else
$(OUT_PATH)/$(IMG_FLOW_NAME): $(DEP_PREFIX)$(libdir)/libimg_algo_${AMBA_IMG_ARCH}.a $(DEP_PREFIX)$(libdir)/libimg_generic_${AMBA_IMG_ARCH}.a
endif
$(eval $(call add-liba-build,$(IMGFLOW_LIBA_NAME),$(SRCS),$(IMGFLOW_LIBA_DEPS)))

all: $(LIB_TARGETS)

clean: clean_objs
	@-rm -f $(LIB_TARGETS)
	@echo "Clean $(PACKAGE_NAME) Done."

ifeq ($(AMBA_IMG_ARCH), cv2x)
install: install_libs install_datas_aaa_config install_datas_aisp_config install_datas_cms_config install_todir_pkgconfig
else
install: install_libs install_datas_aaa_config install_datas_aisp_config install_todir_pkgconfig
endif
