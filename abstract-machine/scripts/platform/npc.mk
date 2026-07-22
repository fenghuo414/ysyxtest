AM_SRCS := riscv/npc/start.S \
           riscv/npc/trm.c \
           riscv/npc/ioe.c \
           riscv/npc/timer.c \
           riscv/npc/input.c \
           riscv/npc/cte.c \
           riscv/npc/trap.S \
           platform/dummy/vme.c \
           platform/dummy/mpe.c

CFLAGS    += -fdata-sections -ffunction-sections
LDSCRIPTS += $(AM_HOME)/scripts/linker.ld
LDFLAGS   += --defsym=_pmem_start=0x80000000 --defsym=_entry_offset=0x0
LDFLAGS   += --gc-sections -e _start

NPC_DIR ?= $(AM_HOME)/../npc/D4/scpu
NPC_EXE_DEFAULT := $(NPC_DIR)/build/obj_dir/Vtop
NPC_STAMP := $(NPC_DIR)/build/.last_build_flags
REQ_DIFFTEST := $(if $(filter 1,$(DIFFTEST)),1,0)
REQ_ITRACE := $(if $(filter 1,$(ITRACE)),1,0)
REQ_MTRACE := $(if $(filter 1,$(MTRACE)),1,0)
REQ_FTRACE := $(if $(filter 1,$(FTRACE)),1,0)
NPC_BUILD_FLAGS := ITRACE=$(REQ_ITRACE) MTRACE=$(REQ_MTRACE) FTRACE=$(REQ_FTRACE) DIFFTEST=$(REQ_DIFFTEST)

MAINARGS_MAX_LEN = 64
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)

insert-arg: image
	@python $(AM_HOME)/tools/insert-arg.py $(IMAGE).bin $(MAINARGS_MAX_LEN) $(MAINARGS_PLACEHOLDER) "$(mainargs)"

image: image-dep
	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt
	@echo + OBJCOPY "->" $(IMAGE_REL).bin
	@$(OBJCOPY) -S --set-section-flags .bss=alloc,contents -O binary $(IMAGE).elf $(IMAGE).bin

NPC_DIR ?= $(AM_HOME)/../npc/D4/scpu
NPC_EXE := $(NPC_DIR)/build/obj_dir/Vtop


run: insert-arg
	@echo "=== Run on NPC ==="
	@$(OBJCOPY) -O ihex $(IMAGE).elf $(IMAGE).hex
	@$(NPC_EXE) $(IMAGE).hex \
		$(if $(filter 1,$(BATCH)),-b,) \
		--elf $(IMAGE).elf

.PHONY: insert-arg
