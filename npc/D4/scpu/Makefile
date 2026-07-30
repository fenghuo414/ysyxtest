TOPNAME := top
BUILD_DIR := build
.DEFAULT_GOAL := all

trace ?= 0
difftest ?= 0
batch ?= 0
wave ?= 0

TRACE ?= $(trace)
DIFFTEST ?= $(difftest)
BATCH ?= $(batch)
WAVE ?= $(wave)

ITRACE ?= $(TRACE)
MTRACE ?= $(TRACE)
FTRACE ?= $(TRACE)

CONFIG_TAG := i$(ITRACE)-m$(MTRACE)-f$(FTRACE)-d$(DIFFTEST)
OBJ_DIR := $(BUILD_DIR)/obj_dir-$(CONFIG_TAG)
BIN := $(OBJ_DIR)/V$(TOPNAME)

VERILATOR := verilator
VERILATOR_FLAGS := -Wall -Wno-UNUSEDSIGNAL -Wno-WIDTHTRUNC \
                   -Wno-WIDTHEXPAND -Wno-CASEINCOMPLETE \
                   --cc --exe --build --trace-fst -Mdir $(OBJ_DIR)

VSRC := $(shell find vsrc -name "*.v")
CSRC := $(shell find csrc -name "*.cpp")
CSRC_C := $(shell find csrc -name "*.c")
TSRC := $(shell [ -d tool ] && find tool -name "*.c" || true)

HEX ?= build/mem.hex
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

RUN_ARGS += $(NPC_ARGS)

all: build

build:
	$(VERILATOR) $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		$(VSRC) $(CSRC) $(CSRC_C) $(TSRC) \
		$(addprefix -CFLAGS ,$(CXXFLAGS)) \
		$(addprefix -LDFLAGS ,$(LDFLAGS))

run: build
	@if [ ! -f "$(HEX)" ]; then \
		echo "NPC image not found: $(HEX)"; \
		exit 1; \
	fi
ifeq ($(DIFFTEST),1)
	@if [ ! -f "$(REF_SO)" ]; then \
		echo "Difftest reference not found: $(REF_SO)"; \
		echo "Build the NEMU shared reference or set REF_SO=<path>."; \
		exit 1; \
	fi
endif
	@echo "Run $(BIN) with HEX=$(HEX)"
	@$(DIFFTEST_ENV) $(BIN) "$(HEX)" $(RUN_ARGS)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all build run clean
