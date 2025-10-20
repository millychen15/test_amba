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

#DEPS(amba.mk) idsp-test(jobserver): &&??generic-header &&??ambvideo-header \
	&&||lua &&??ambaimg-header &&??libimgflow &&??libeazy-dds

PACKAGE_NAME = idsp-test
PACKAGE_DEPS = generic-header ambvideo-header lua ambaimg-header libimgflow libeazy-dds

BOARD_CONFIG ?= $(ENV_DEP_ROOT)/usr/include/board/board_config
include $(BOARD_CONFIG)

STRICT=y

.PHONY: all clean install

all:
	@echo "Build $(PACKAGE_NAME) Done."

include $(ENV_MAKE_DIR)/inc.app.mk

### test_aaa_service
test_aaa_service-srcs = test_aaa_service.c product_parse_lua.c custom_img_flow_op.c
test_aaa_service-ldflags += $(patsubst %,-l%,img_flow_cv5x lua m pthread dl eazy_dds)
$(eval $(call add-bin-build,test_aaa_service,$(test_aaa_service-srcs),$(test_aaa_service-ldflags)))

### test_raw_seq
test_raw_seq-srcs = test_raw_seq.c
$(eval $(call add-bin-build,test_raw_seq,$(test_raw_seq-srcs)))

### customer_loop
ifeq ($(CONFIG_AMBARELLA_CUSTOMER_LOOP_UNIT_TEST), y)
IMG_FLOW_PATH = $(ENV_TOP_DIR)/packages/idsp/img_flow/img_${AMBA_IMG_ARCH}/src
customer_loop-srcs = customer_loop.c
CFLAGS  += -I$(IMG_FLOW_PATH)
#customer_loop-ldflags += $(patsubst %,-l%,img_algo_cv5x_dyn lua m pthread dl eazy_dds)
customer_loop-ldflags += $(patsubst %,-l%, img_flow_cv5x lua m pthread dl eazy_dds)
$(eval $(call add-bin-build,customer_loop,$(customer_loop-srcs),$(customer_loop-ldflags)))
endif
all: $(BIN_TARGETS)

clean: clean_objs
	@-rm -f $(BIN_TARGETS)
	@echo "Clean $(PACKAGE_NAME) Done."

install: install_bins
