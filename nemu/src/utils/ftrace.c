/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <elf.h>
#include <ftrace.h>
#include <utils.h>

#ifdef CONFIG_FTRACE

typedef struct {
  vaddr_t addr;
  uint32_t size;
  const char *name;
} FtraceSym;

static uint8_t *elf_buf = NULL;
static size_t elf_size = 0;
static FtraceSym *ftrace_syms = NULL;
static size_t ftrace_sym_count = 0;
static int ftrace_depth = 0;

#ifdef CONFIG_ISA64
#define Elf_Ehdr Elf64_Ehdr
#define Elf_Shdr Elf64_Shdr
#define Elf_Sym  Elf64_Sym
#define ELF_ST_TYPE ELF64_ST_TYPE
#else
#define Elf_Ehdr Elf32_Ehdr
#define Elf_Shdr Elf32_Shdr
#define Elf_Sym  Elf32_Sym
#define ELF_ST_TYPE ELF32_ST_TYPE
#endif

static void ftrace_build_indent(char *buf, size_t buf_size) {
  int n = ftrace_depth * 2;
  if ((size_t)n >= buf_size) {
    n = (int)buf_size - 1;
  }
  if (n < 0) {
    n = 0;
  }
  memset(buf, ' ', (size_t)n);
  buf[n] = '\0';
}

static void ftrace_load_symbols(const uint8_t *data, size_t size) {
  const Elf_Ehdr *eh = (const Elf_Ehdr *)data;
  Assert(size >= sizeof(*eh), "ELF file too small");

  const uint8_t *ident = eh->e_ident;
  Assert(ident[EI_MAG0] == ELFMAG0 && ident[EI_MAG1] == ELFMAG1 &&
         ident[EI_MAG2] == ELFMAG2 && ident[EI_MAG3] == ELFMAG3,
         "Invalid ELF magic");

#ifdef CONFIG_ISA64
  Assert(ident[EI_CLASS] == ELFCLASS64, "Expected ELF64");
#else
  Assert(ident[EI_CLASS] == ELFCLASS32, "Expected ELF32");
#endif

  Assert(eh->e_shoff != 0 && eh->e_shentsize != 0 && eh->e_shnum != 0,
         "Missing section headers");
  Assert(eh->e_shoff + (size_t)eh->e_shnum * eh->e_shentsize <= size,
         "Section headers out of range");

  const Elf_Shdr *shdrs = (const Elf_Shdr *)(data + eh->e_shoff);
  const Elf_Shdr *symtab = NULL;
  const Elf_Shdr *strtab = NULL;

  for (int i = 0; i < eh->e_shnum; i++) {
    if (shdrs[i].sh_type == SHT_SYMTAB) {
      symtab = &shdrs[i];
      if (symtab->sh_link < eh->e_shnum) {
        strtab = &shdrs[symtab->sh_link];
      }
      break;
    }
  }

  if (symtab == NULL || strtab == NULL) {
    Log("No symbol table found, ftrace disabled");
    return;
  }

  Assert(symtab->sh_offset + symtab->sh_size <= size, "Symtab out of range");
  Assert(strtab->sh_offset + strtab->sh_size <= size, "Strtab out of range");

  const Elf_Sym *syms = (const Elf_Sym *)(data + symtab->sh_offset);
  const char *strs = (const char *)(data + strtab->sh_offset);
  size_t sym_count = symtab->sh_size / sizeof(Elf_Sym);

  ftrace_syms = (FtraceSym *)malloc(sym_count * sizeof(FtraceSym));
  Assert(ftrace_syms != NULL, "Failed to allocate ftrace symbols");

  for (size_t i = 0; i < sym_count; i++) {
    const Elf_Sym *s = &syms[i];
    if (ELF_ST_TYPE(s->st_info) != STT_FUNC) {
      continue;
    }
    if (s->st_size == 0 || s->st_value == 0) {
      continue;
    }
    const char *name = (s->st_name < strtab->sh_size) ? (strs + s->st_name) : "";
    ftrace_syms[ftrace_sym_count].addr = (vaddr_t)s->st_value;
    ftrace_syms[ftrace_sym_count].size = (uint32_t)s->st_size;
    ftrace_syms[ftrace_sym_count].name = name;
    ftrace_sym_count++;
  }

  Log("Ftrace loaded %zu symbols", ftrace_sym_count);
}

static const char *ftrace_lookup(vaddr_t addr) {
  for (size_t i = 0; i < ftrace_sym_count; i++) {
    vaddr_t start = ftrace_syms[i].addr;
    vaddr_t end = start + ftrace_syms[i].size;
    if (addr >= start && addr < end) {
      return ftrace_syms[i].name;
    }
  }
  return "???";
}

void init_ftrace(const char *elf_file) {
  if (elf_file == NULL) {
    return;
  }
  FILE *fp = fopen(elf_file, "rb");
  Assert(fp != NULL, "Can not open '%s'", elf_file);

  fseek(fp, 0, SEEK_END);
  elf_size = (size_t)ftell(fp);
  fseek(fp, 0, SEEK_SET);

  elf_buf = (uint8_t *)malloc(elf_size);
  Assert(elf_buf != NULL, "Failed to allocate ELF buffer");
  int ret = fread(elf_buf, elf_size, 1, fp);
  assert(ret == 1);
  fclose(fp);

  ftrace_load_symbols(elf_buf, elf_size);
}

void ftrace_call(vaddr_t pc, vaddr_t target) {
  if (!FTRACE_COND || ftrace_sym_count == 0) {
    return;
  }
  char indent[64];
  ftrace_build_indent(indent, sizeof(indent));
  const char *name = ftrace_lookup(target);
  log_write("%s" FMT_WORD ": call [%s@" FMT_WORD "]\n", indent, pc, name, target);
  ftrace_depth++;
}

void ftrace_ret(vaddr_t pc) {
  if (!FTRACE_COND || ftrace_sym_count == 0) {
    return;
  }
  if (ftrace_depth > 0) {
    ftrace_depth--;
  }
  char indent[64];
  ftrace_build_indent(indent, sizeof(indent));
  const char *name = ftrace_lookup(pc);
  log_write("%s" FMT_WORD ": ret  [%s]\n", indent, pc, name);
}

#else
void init_ftrace(const char *elf_file) { (void)elf_file; }
void ftrace_call(vaddr_t pc, vaddr_t target) { (void)pc; (void)target; }
void ftrace_ret(vaddr_t pc) { (void)pc; }
#endif
