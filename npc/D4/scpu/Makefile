TOPNAME = top
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(OBJ_DIR)/V$(TOPNAME)

VERILATOR = verilator
# 忽略部分 warning，不让 warning 当 error
VERILATOR_FLAGS = -Wall -Wno-UNUSEDSIGNAL -Wno-WIDTHTRUNC -Wno-WIDTHEXPAND -Wno-CASEINCOMPLETE \
                  --cc --exe --build --trace-fst -Mdir $(OBJ_DIR)

VSRC = $(shell find vsrc -name "*.v")
CSRC = $(shell find csrc -name "*.cpp")

all: sim

$(shell mkdir -p $(OBJ_DIR))

sim:
	@echo "=== Compile and Simulate RTL with NVBoard ==="
	# 可选：记录 git commit
	# $(call git_commit, "sim RTL") 
	$(VERILATOR) $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		$(VSRC) $(CSRC) \
		$(NVBOARD_HOME)/build/nvboard.a \
		$(addprefix -CFLAGS , $(CXXFLAGS)) \
		$(addprefix -LDFLAGS , $(LDFLAGS))
	# 编译生成的可执行文件
	$(BIN)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all sim clean

# NVBoard Makefile 引用
include ../../../Makefile
