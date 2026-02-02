TOPNAME = top
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(OBJ_DIR)/V$(TOPNAME)



VERILATOR = verilator
VERILATOR_FLAGS = -Wall --cc --exe --build --trace-fst -Mdir $(OBJ_DIR)

VSRC = $(shell find vsrc -name "*.v")
CSRC = $(shell find csrc -name "*.cpp")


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
