# ===================== 配置 =====================
TOPNAME = top
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(OBJ_DIR)/V$(TOPNAME)

NVBOARD_HOME ?= /home/miss/ysyx-workbench/nvboard

VERILATOR = verilator
VERILATOR_FLAGS = -Wall --cc --exe --build --trace-fst -Mdir $(OBJ_DIR)

VSRC = $(shell find vsrc -name "*.v")
CSRC = $(shell find csrc -name "*.cpp")

CXXFLAGS = -O3 -I$(NVBOARD_HOME)/usr/include -I/usr/include/SDL2 -D_REENTRANT \
           -DTOP_NAME="\"V$(TOPNAME)\""
LDFLAGS  = $(NVBOARD_HOME)/build/nvboard.a -lSDL2 -lSDL2_image -lSDL2_ttf

# ===================== 规则 =====================
all: sim

$(shell mkdir -p $(OBJ_DIR))

sim:
	@echo "=== Compile and Simulate RTL with NVBoard ==="
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	$(VERILATOR) $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		$(VSRC) $(CSRC) \
		$(NVBOARD_HOME)/build/nvboard.a \
		$(addprefix -CFLAGS , $(CXXFLAGS)) \
		$(addprefix -LDFLAGS , $(LDFLAGS))
	$(BIN)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all sim clean
include ../../../Makefile
