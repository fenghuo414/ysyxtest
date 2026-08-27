#include "ftrace.h"

#include <elf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

struct FuncSym {
  uint32_t start;
  uint32_t end;
  std::string name;
};

static std::vector<FuncSym> g_funcs;
static int g_elf_loaded = 0;

static int load_symbols_from_table(const uint8_t *data, size_t sz,
                                   const Elf32_Shdr &symtab,
                                   const Elf32_Shdr &strtab) {
  if (symtab.sh_offset + symtab.sh_size > sz) return 0;
  if (strtab.sh_offset + strtab.sh_size > sz) return 0;
  if (symtab.sh_entsize != sizeof(Elf32_Sym) || symtab.sh_entsize == 0) return 0;

  const auto *syms = reinterpret_cast<const Elf32_Sym *>(data + symtab.sh_offset);
  const size_t n = symtab.sh_size / sizeof(Elf32_Sym);
  const char *strs = reinterpret_cast<const char *>(data + strtab.sh_offset);
  const size_t strsz = strtab.sh_size;

  int added = 0;
  for (size_t i = 0; i < n; i++) {
    const Elf32_Sym &s = syms[i];
    if (ELF32_ST_TYPE(s.st_info) != STT_FUNC) continue;
    if (s.st_value == 0) continue;
    if (s.st_name >= strsz) continue;
    const char *name = strs + s.st_name;
    if (*name == '\0') continue;

    FuncSym f;
    f.start = s.st_value;
    f.end = (s.st_size == 0) ? s.st_value : (uint32_t)(s.st_value + s.st_size);
    f.name = name;
    g_funcs.push_back(f);
    added++;
  }
  return added;
}

void ftrace_load_elf(const char *elf_path) {
  g_funcs.clear();
  g_elf_loaded = 0;

  if (!elf_path || elf_path[0] == '\0') {
    return;
  }

  FILE *fp = fopen(elf_path, "rb");
  if (!fp) {
    fprintf(stderr, "ftrace: cannot open ELF %s\n", elf_path);
    return;
  }

  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    return;
  }
  long fs = ftell(fp);
  if (fs <= 0) {
    fclose(fp);
    return;
  }
  rewind(fp);

  std::vector<uint8_t> file_data((size_t)fs);
  if (fread(file_data.data(), 1, file_data.size(), fp) != file_data.size()) {
    fclose(fp);
    return;
  }
  fclose(fp);

  if (file_data.size() < sizeof(Elf32_Ehdr)) {
    fprintf(stderr, "ftrace: invalid ELF (too small): %s\n", elf_path);
    return;
  }

  const auto *eh = reinterpret_cast<const Elf32_Ehdr *>(file_data.data());
  if (memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0 ||
      eh->e_ident[EI_CLASS] != ELFCLASS32 ||
      eh->e_ident[EI_DATA] != ELFDATA2LSB) {
    fprintf(stderr, "ftrace: unsupported ELF format: %s\n", elf_path);
    return;
  }

  if (eh->e_shoff == 0 || eh->e_shentsize != sizeof(Elf32_Shdr)) {
    fprintf(stderr, "ftrace: no section header table: %s\n", elf_path);
    return;
  }

  const size_t sht_end = (size_t)eh->e_shoff + (size_t)eh->e_shnum * sizeof(Elf32_Shdr);
  if (sht_end > file_data.size()) {
    fprintf(stderr, "ftrace: broken section header table: %s\n", elf_path);
    return;
  }

  const auto *shdrs = reinterpret_cast<const Elf32_Shdr *>(file_data.data() + eh->e_shoff);

  int total = 0;
  for (int i = 0; i < eh->e_shnum; i++) {
    const Elf32_Shdr &sh = shdrs[i];
    if (sh.sh_type != SHT_SYMTAB && sh.sh_type != SHT_DYNSYM) continue;
    if (sh.sh_link >= (uint32_t)eh->e_shnum) continue;
    total += load_symbols_from_table(file_data.data(), file_data.size(), sh, shdrs[sh.sh_link]);
  }

  if (total == 0) {
    fprintf(stderr, "ftrace: no function symbols found in %s\n", elf_path);
    return;
  }

  std::sort(g_funcs.begin(), g_funcs.end(),
            [](const FuncSym &a, const FuncSym &b) {
              if (a.start != b.start) return a.start < b.start;
              return a.end < b.end;
            });

  g_elf_loaded = 1;
  fprintf(stderr, "ftrace: loaded %zu function symbols from %s\n", g_funcs.size(), elf_path);
}

const char *ftrace_find_func(uint32_t addr, uint32_t *start, uint32_t *end) {
  if (!g_elf_loaded || g_funcs.empty()) return NULL;

  const FuncSym *best = NULL;
  for (const auto &f : g_funcs) {
    if (f.start <= addr && (f.end == f.start || addr < f.end)) {
      best = &f;
      break;
    }
    if (f.start > addr) break;
  }

  if (!best) {
    for (const auto &f : g_funcs) {
      if (f.start <= addr) best = &f;
      else break;
    }
  }

  if (!best) return NULL;
  if (start) *start = best->start;
  if (end) *end = best->end;
  return best->name.c_str();
}
