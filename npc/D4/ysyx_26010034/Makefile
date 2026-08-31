BUILD_DIR := build
.DEFAULT_GOAL := all

trace ?= 0
difftest ?= 0
batch ?= 0
wave ?= 0
nvboard ?= 0

TRACE ?= $(trace)
DIFFTEST ?= $(difftest)
BATCH ?= $(batch)
WAVE ?= $(wave)
NVBOARD ?= $(nvboard)

ITRACE ?= $(TRACE)
MTRACE ?= $(TRACE)
FTRACE ?= $(TRACE)

YSYXSOC_HOME ?= $(abspath ../../../ysyxSoC)
NVBOARD_HOME ?= $(abspath ../../../nvboard)
export NVBOARD_HOME

TOPNAME := ysyxSoCFull

CONFIG_TAG := i$(ITRACE)-m$(MTRACE)-f$(FTRACE)-d$(DIFFTEST)-n$(NVBOARD)
OBJ_DIR := $(BUILD_DIR)/obj_dir-$(CONFIG_TAG)
BIN := $(OBJ_DIR)/V$(TOPNAME)

VERILATOR := verilator
VERILATOR_FLAGS := -Wall \
                   -Wno-UNUSEDSIGNAL \
                   -Wno-WIDTHTRUNC \
                   -Wno-WIDTHEXPAND \
                   -Wno-CASEINCOMPLETE \
                   -Wno-PINCONNECTEMPTY \
                   -Wno-DECLFILENAME \
                   -Wno-fatal \
                   -Ivsrc \
                   --cc \
                   --exe \
                   --build \
                   --trace-fst \
                   -Mdir $(OBJ_DIR)


VSRC := $(shell find vsrc -name "*.v" \
        ! -name "memory.v" \
        ! -name "uart.v" \
        ! -name "xbar.v")

CSRC := $(shell find csrc -name "*.cpp")
CSRC_C := $(shell find csrc -name "*.c")
CSRC_H := $(shell find csrc -name "*.h") \
          $(shell find csrc -name "*.hpp")
TSRC := $(shell [ -d tool ] && find tool -name "*.c" || true)

YSYXSOC_VSRC := $(shell find "$(YSYXSOC_HOME)/perip" -name "*.v") \
                 $(YSYXSOC_HOME)/build/ysyxSoCFull.v

VSRC += $(YSYXSOC_VSRC)

VERILATOR_FLAGS += \
    -I$(YSYXSOC_HOME)/perip/uart16550/rtl \
    -I$(YSYXSOC_HOME)/perip/spi/rtl \
    --timescale "1ns/1ns" \
    --no-timing \
    --autoflush

CXXFLAGS += -DYSYXSOC

NVBOARD_EXTRA :=
NVBOARD_DEPS :=

ifeq ($(NVBOARD),1)

NXDC_FILES := constr/ysyxSoCFull.nxdc

SRC_AUTO_BIND := $(abspath $(BUILD_DIR)/auto_bind.cpp)

CSRC += $(SRC_AUTO_BIND)

CXXFLAGS += -DNVBOARD
CXXFLAGS += -I$(NVBOARD_HOME)/usr/include


include $(NVBOARD_HOME)/scripts/nvboard.mk

NVBOARD_EXTRA += $(NVBOARD_ARCHIVE)
NVBOARD_DEPS += $(NVBOARD_ARCHIVE)

$(SRC_AUTO_BIND): $(NXDC_FILES)
	@mkdir -p "$(@D)"
	python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $^ $@

endif

MROM_IMG ?=
ELF ?=
REF_SO ?= $(abspath ../../../nemu/build/riscv32-nemu-interpreter-so)

include ../../../Makefile

LDFLAGS += -lreadline

ifeq ($(ITRACE),1)
CXXFLAGS += -DITRACE
$(info ITRACE enabled)
endif

ifeq ($(FTRACE),1)
CXXFLAGS += -DFTRACE
$(info FTRACE enabled)
endif

ifneq ($(filter 1,$(ITRACE) $(FTRACE)),)
CXXFLAGS += -I/usr/include
LDFLAGS += -lcapstone
$(info TRACE disasm enabled: link capstone)
endif

ifeq ($(MTRACE),1)
CXXFLAGS += -DMTRACE
$(info MTRACE enabled)
endif

ifeq ($(DIFFTEST),1)

CXXFLAGS += -DDIFFTEST
LDFLAGS += -ldl

DIFFTEST_ENV := env REF_SO="$(REF_SO)"

ifneq ($(filter run,$(MAKECMDGOALS)),)
ifeq ($(wildcard $(REF_SO)),)
$(error DIFFTEST=1 but reference shared object was not found: $(REF_SO). Build the NEMU shared reference or set REF_SO=<path>)
endif
endif

$(info DIFFTEST enabled: REF_SO=$(REF_SO))

else

DIFFTEST_ENV := env -u REF_SO
$(info DIFFTEST disabled)

endif

RUN_ARGS :=

ifeq ($(BATCH),1)
RUN_ARGS += -b
endif

ifeq ($(WAVE),1)
RUN_ARGS += --wave
endif

ifneq ($(strip $(ELF)),)
RUN_ARGS += --elf "$(ELF)"
endif

ifneq ($(strip $(MROM_IMG)),)
RUN_ARGS += --mrom "$(MROM_IMG)"
endif

RUN_ARGS += $(NPC_ARGS)

all: build

build: $(BIN)

$(OBJ_DIR):
	@mkdir -p "$@"

$(BIN): $(VSRC) \
        $(CSRC) \
        $(CSRC_C) \
        $(CSRC_H) \
        $(TSRC) \
        $(NVBOARD_DEPS) \
        Makefile | $(OBJ_DIR)
	$(VERILATOR) $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		$(VSRC) \
		$(CSRC) \
		$(CSRC_C) \
		$(TSRC) \
		$(NVBOARD_EXTRA) \
		$(addprefix -CFLAGS ,$(CXXFLAGS)) \
		$(addprefix -LDFLAGS ,$(LDFLAGS))

run: build
	@echo "Run $(BIN) with ysyxSoC MROM"
	@$(DIFFTEST_ENV) $(BIN) $(RUN_ARGS)

sim:
	$(call git_commit, "sim RTL")
	$(MAKE) NVBOARD=1 run

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all build run sim clean