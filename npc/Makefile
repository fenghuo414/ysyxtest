TOPNAME = top
NXDC_FILES = constr/top.nxdc

BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(OBJ_DIR)/V$(TOPNAME)

VERILATOR = verilator
VERILATOR_FLAGS = -Wall --cc --exe --build -Mdir $(OBJ_DIR)

VSRC = $(shell find vsrc -name "*.v")
CSRC = $(shell find csrc -name "*.cpp")

# 引入 NVBoard 规则（只 include 一次）
include $(NVBOARD_HOME)/scripts/nvboard.mk

# 手动补充头文件路径（关键！）
CXXFLAGS += -I$(NVBOARD_HOME)/uesr/include
LDFLAGS  += -lSDL2 -lSDL2_image -lSDL2_ttf

all: sim

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	$(VERILATOR) $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		$(VSRC) $(CSRC) $(NVBOARD_ARCHIVE) \
		$(addprefix -CFLAGS , $(CXXFLAGS)) \
		$(addprefix -LDFLAGS , $(LDFLAGS))
	$(BIN)

clean:
	rm -rf $(BUILD_DIR)

include ../Makefile
