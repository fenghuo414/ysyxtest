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

MAINARGS_MAX_LEN = 64
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)

insert-arg: image
	@python $(AM_HOME)/tools/insert-arg.py $(IMAGE).bin $(MAINARGS_MAX_LEN) $(MAINARGS_PLACEHOLDER) "$(mainargs)"

image: image-dep
	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt
	@echo + OBJCOPY "->" $(IMAGE_REL).bin
	@$(OBJCOPY) -S --set-section-flags .bss=alloc,contents -O binary $(IMAGE).elf $(IMAGE).bin

run: insert-arg
    @echo "=== Run on NPC ==="
    @if [ -f $(IMAGE).elf ]; then \
      echo "Converting $(IMAGE).elf -> $(IMAGE).hex"; \
      $(OBJCOPY) -O ihex $(IMAGE).elf $(IMAGE).hex; \
    fi; \
    # locate NPC executable: prefer AM_HOME relative build, then local build, or fail
    if [ -x "$(AM_HOME)/../npc/D4/scpu/build/obj_dir/Vtop" ]; then \
      NPC_EXE="$(AM_HOME)/../npc/D4/scpu/build/obj_dir/Vtop"; \
    elif [ -x "build/obj_dir/Vtop" ]; then \
      NPC_EXE="build/obj_dir/Vtop"; \
    elif command -v Vtop >/dev/null 2>&1; then \
      NPC_EXE="$(shell command -v Vtop)"; \
    else \
      echo "NPC executable not found. Build npc or set NPC_EXE path in Makefile."; exit 1; \
    fi; \
    echo "Running $(IMAGE).hex on $$NPC_EXE"; \
    $$NPC_EXE $(IMAGE).hex

.PHONY: insert-arg
