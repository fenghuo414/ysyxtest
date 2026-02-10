#***************************************************************************************
# Copyright (c) 2014-2024 Zihao Yu, Nanjing University
#
# NEMU is licensed under Mulan PSL v2.
# You can use this software according to the terms and conditions of the Mulan PSL v2.
# You may obtain a copy of Mulan PSL v2 at:
#          http://license.coscl.org.cn/MulanPSL2
#
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
# EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
# MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
#
# See the Mulan PSL v2 for more details.
#**************************************************************************************/

-include $(NEMU_HOME)/../Makefile
include $(NEMU_HOME)/scripts/build.mk

include $(NEMU_HOME)/tools/difftest.mk

compile_git:
	$(call git_commit, "compile NEMU")
$(BINARY):: compile_git

# Some convenient rules

override ARGS ?= --log=$(BUILD_DIR)/nemu-log.txt
override ARGS += $(ARGS_DIFF)

# By default, NEMU runs in batch mode (-b) when using `make run`.
# Set BATCH=0 to enter the interactive monitor, e.g. `make BATCH=0 run`.
BATCH ?= 1
ifeq ($(BATCH),1)
override ARGS += -b
endif

# Command to execute NEMU
IMG ?=
NEMU_EXEC := $(BINARY) $(ARGS) $(IMG)

override CFLAGS += -I$(NEMU_HOME)/include

RUN_UNDER_GDB ?= 0

run-env: $(BINARY) $(DIFF_REF_SO)

run: run-env
	$(call git_commit, "run NEMU")
	@if [ "$(BATCH)" = "0" ]; then \
		echo "提示: BATCH=0 仅对 NEMU 生效，进入 sdb 请在 NEMU 目录执行: make sdb"; \
	fi
	@if [ "$(RUN_UNDER_GDB)" = "1" ]; then \
		gdb -s $(BINARY) --args $(NEMU_EXEC); \
	else \
		$(NEMU_EXEC); \
	fi

gdb: run-env
	$(call git_commit, "gdb NEMU")
	gdb -s $(BINARY) --args $(NEMU_EXEC)

sdb: run-env
	$(call git_commit, "sdb NEMU")
	$(BINARY) $(filter-out -b,$(ARGS)) $(IMG)

clean-tools = $(dir $(shell find ./tools -maxdepth 2 -mindepth 2 -name "Makefile"))
$(clean-tools):
	-@$(MAKE) -s -C $@ clean
clean-tools: $(clean-tools)
clean-all: clean distclean clean-tools

.PHONY: run gdb run-env clean-tools clean-all $(clean-tools) sdb help

help:
	@echo "用法示例: make ARCH=$$ISA-nemu ALL=crc32 run"
	@echo "批处理模式: BATCH=1 (默认)；交互模式: BATCH=0；进入 sdb: make sdb"
