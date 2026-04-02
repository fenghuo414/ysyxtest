TOPNAME = top
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(OBJ_DIR)/V$(TOPNAME)

VERILATOR = verilator

VERILATOR_FLAGS = -Wall -Wno-UNUSEDSIGNAL -Wno-WIDTHTRUNC -Wno-WIDTHEXPAND -Wno-CASEINCOMPLETE \
                  --cc --exe --build --trace-fst -Mdir $(OBJ_DIR)

VSRC = $(shell find vsrc -name "*.v")
CSRC = $(shell find csrc -name "*.cpp")
CSRC_C = $(shell find csrc -name "*.c")
TSRC = $(shell [ -d tool ] && find tool -name "*.c" || true)

HEX ?= build/mem.hex  

all: sim

$(shell mkdir -p $(OBJ_DIR))

sim:
	@echo "=== Compile and Simulate RTL with NVBoard ==="
	# 可选：记录 git commit
	# $(call git_commit, "sim RTL") 
		$(VERILATOR) $(VERILATOR_FLAGS) \
			--top-module $(TOPNAME) \
			$(VSRC) $(CSRC) $(CSRC_C) $(TSRC) \
			$(addprefix -CFLAGS , $(CXXFLAGS)) \
			$(addprefix -LDFLAGS , $(LDFLAGS))
	# 若 HEX 存在则运行；否则只构建可执行文件
	@if [ -n "$(HEX)" ] && [ -f "$(HEX)" ]; then \
		echo "Run $(BIN) with HEX=$(HEX)"; \
		$(BIN) $(HEX) $(NPC_ARGS); \
	else \
		echo "Skip run: HEX file not found ($(HEX)); build only."; \
	fi

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all sim clean run

run: sim
	@true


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
$(info MTRACE enabled: enable memory trace logging)
endif

ifeq ($(DIFFTEST),1)
CXXFLAGS += -DDIFFTEST
LDFLAGS += -ldl
$(info DIFFTEST enabled: dynamic ref linkage)
endif
