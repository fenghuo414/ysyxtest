TOPNAME = top
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj_dir

VERILATOR = verilator
VERILATOR_FLAGS = -Wall --cc --exe --build -Mdir $(OBJ_DIR) --trace-fst

VSRC = $(shell find vsrc -name "*.v")
CSRC = $(shell find csrc -name "*.cpp")

all: sim

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	$(VERILATOR) $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		$(VSRC) $(CSRC)
	$(OBJ_DIR)/V$(TOPNAME)

clean:
	rm -rf $(BUILD_DIR)

include ../Makefile