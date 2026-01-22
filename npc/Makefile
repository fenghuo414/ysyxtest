include $(NVBOARD_HOME)/scripts/nvboard.mk
TOPNAME = top
NXDC_FILES = constr/top.nxdc

BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(OBJ_DIR)/V$(TOPNAME)

VERILATOR = verilator
VERILATOR_FLAGS = -Wall --cc --exe --build -Mdir $(OBJ_DIR)

VSRC = $(shell find vsrc -name "*.v")
CSRC = $(shell find csrc -name "*.cpp")

all: sim

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	$(VERILATOR) $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		$(VSRC) $(CSRC) $(NVBOARD_ARCHIVE) \
		$(addprefix -CFLAGS , $(CXXFLAGS)) \
		$(addprefix -LDFLAGS , $(LDFLAGS))
	$(OBJ_DIR)/V$(TOPNAME)

clean:
	rm -rf $(BUILD_DIR)

include $(NVBOARD_HOME)/scripts/nvboard.mk
include ../Makefile
