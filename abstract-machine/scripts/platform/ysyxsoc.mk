AM_SRCS :=  riscv/ysyxsoc/trm.c \
            riscv/ysyxsoc/ioe.c  \
			riscv/npc/timer.c  \
			riscv/ysyxsoc/input.c  \
			riscv/ysyxsoc/gpu.c  \
			riscv/npc/cte.c \
            riscv/npc/trap.S \
			platform/dummy/vme.c \
            platform/dummy/mpe.c

           


PMEM_START := 0x30000000

CFLAGS    += -fdata-sections -ffunction-sections
LDSCRIPTS += $(AM_HOME)/scripts/ysyxsoc.ld
LDFLAGS   += --defsym=_pmem_start=$(PMEM_START)   --defsym=_entry_offset=0x0
LDFLAGS   += --gc-sections -e _start

NPC_DIR ?= $(AM_HOME)/../npc/D4/ysyx_26010034

MAINARGS_MAX_LEN = 64
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here

CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN)   -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)

insert-arg: image
	@python $(AM_HOME)/tools/insert-arg.py $(IMAGE).bin $(MAINARGS_MAX_LEN) 	$(MAINARGS_PLACEHOLDER) "$(mainargs)"

image: image-dep
	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt
	@echo + OBJCOPY "->" $(IMAGE_REL).bin
	@$(OBJCOPY) -S  -O binary $(IMAGE).elf $(IMAGE).bin

run: insert-arg
	@$(MAKE) -C $(NPC_DIR) \
	  MROM_IMG="$(abspath $(IMAGE).bin)" \
	  ELF="$(abspath $(IMAGE).elf)" \
	  run

.PHONY: insert-arg run