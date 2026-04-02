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

run: insert-arg
	@echo "=== Run on NPC ==="
	@if [ -f "$(NPC_DIR)/Makefile" ]; then \
	  NEED_REBUILD=0; \
	  if [ ! -x "$(NPC_EXE_DEFAULT)" ] || [ ! -f "$(NPC_STAMP)" ]; then NEED_REBUILD=1; fi; \
	  if [ -f "$(NPC_STAMP)" ] && [ "`cat "$(NPC_STAMP)"`" != "$(NPC_BUILD_FLAGS)" ]; then NEED_REBUILD=1; fi; \
	  if [ -x "$(NPC_EXE_DEFAULT)" ] && [ -n "`find "$(NPC_DIR)/vsrc" "$(NPC_DIR)/csrc" -type f \( -name '*.v' -o -name '*.c' -o -name '*.cpp' \) -newer "$(NPC_EXE_DEFAULT)" -print -quit 2>/dev/null`" ]; then NEED_REBUILD=1; fi; \
	  if [ "$$NEED_REBUILD" = "1" ]; then \
	    echo "Rebuilding NPC with $(NPC_BUILD_FLAGS)"; \
	    $(MAKE) -C "$(NPC_DIR)" clean >/dev/null 2>&1 || true; \
	    if $(MAKE) -C "$(NPC_DIR)" sim $(NPC_BUILD_FLAGS); then \
	      mkdir -p "$(NPC_DIR)/build"; \
	      echo "$(NPC_BUILD_FLAGS)" > "$(NPC_STAMP)"; \
	    else \
	      echo "Warning: NPC rebuild failed; falling back to existing NPC executable if available."; \
	      if [ ! -x "$(NPC_EXE_DEFAULT)" ]; then \
	        echo "No fallback NPC executable found. Trying plain NPC build..."; \
	        $(MAKE) -C "$(NPC_DIR)" sim ITRACE=$(REQ_ITRACE) MTRACE=$(REQ_MTRACE) FTRACE=$(REQ_FTRACE) DIFFTEST=0 >/dev/null 2>&1 || true; \
	      fi; \
	    fi; \
	  fi; \
	fi; \
	if [ -f $(IMAGE).elf ]; then \
	  echo "Converting $(IMAGE).elf -> $(IMAGE).hex"; \
	  $(OBJCOPY) -O ihex $(IMAGE).elf $(IMAGE).hex; \
	fi; \
	if [ -x "$(NPC_EXE_DEFAULT)" ]; then \
	  NPC_EXE="$(NPC_EXE_DEFAULT)"; \
	elif [ -x "build/obj_dir/Vtop" ]; then \
	  NPC_EXE="build/obj_dir/Vtop"; \
	elif command -v Vtop >/dev/null 2>&1; then \
	  NPC_EXE="$(shell command -v Vtop)"; \
	else \
	  echo "NPC executable not found. Build npc or set NPC_EXE path in Makefile."; exit 1; \
	fi; \
	RUN_ARGS="$(NPC_ARGS)"; \
	if [ "$(BATCH)" = "1" ]; then RUN_ARGS="$$RUN_ARGS -b"; fi; \
	ELF_ARG=""; \
	if [ -f "$(IMAGE).elf" ]; then ELF_ARG="--elf $(IMAGE).elf"; fi; \
	echo "Running $(IMAGE).hex on $$NPC_EXE $$RUN_ARGS $$ELF_ARG"; \
	$$NPC_EXE $(IMAGE).hex $$RUN_ARGS $$ELF_ARG

.PHONY: insert-arg
