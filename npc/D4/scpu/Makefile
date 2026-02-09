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
TSRC = $(shell find tool -name "*.c")

HEX ?= build/mem.hex  # 默认值，可以被外部覆盖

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
	# 编译生成的可执行文件并运行，传入 HEX 文件
	$(BIN) $(HEX) $(NPC_ARGS)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all sim clean run

run: sim
	@true

# NVBoard Makefile 引用
include ../../../Makefile

ifeq ($(ITRACE),1)
CXXFLAGS += -DITRACE -I/usr/include
LDFLAGS += -lcapstone
$(info ITRACE enabled: add -DITRACE and link capstone)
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
