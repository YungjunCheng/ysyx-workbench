#include <common.h>
#include <monitor/ftrace.h>

#ifdef CONFIG_FTRACE

#include <elf.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  uint64_t addr;
  uint64_t size;
  const char *name;
} func_sym_t;

static func_sym_t *g_syms = NULL;
static size_t g_nsym = 0;
static char *g_strtab = NULL;
static int g_depth = 0;

#ifndef FTRACE_COND
#define FTRACE_COND true
#endif

static inline bool ftrace_check_cond(vaddr_t pc, vaddr_t target) {
  (void)pc;
  (void)target;
  return FTRACE_COND;
}

static int cmp_by_addr(const void *a, const void *b) {
  const func_sym_t *x = (const func_sym_t *)a;
  const func_sym_t *y = (const func_sym_t *)b;
  if (x->addr < y->addr) return -1;
  if (x->addr > y->addr) return 1;
  return 0;
}

static void ftrace_reset(void) {
  free(g_syms);
  free(g_strtab);
  g_syms = NULL;
  g_strtab = NULL;
  g_nsym = 0;
  g_depth = 0;
}

static bool load_blob(FILE *fp, uint64_t off, void *buf, size_t size) {
  if (off > (uint64_t)LONG_MAX) return false;
  if (fseek(fp, (long)off, SEEK_SET) != 0) return false;
  return fread(buf, 1, size, fp) == size;
}

static bool parse_symtab32(FILE *fp, const Elf32_Ehdr *eh) {
  size_t sh_num = eh->e_shnum;
  size_t shdr_bytes = (size_t)eh->e_shentsize * sh_num;
  Elf32_Shdr *sh = (Elf32_Shdr *)malloc(shdr_bytes);
  if (!sh) return false;
  if (!load_blob(fp, eh->e_shoff, sh, shdr_bytes)) {
    free(sh);
    return false;
  }

  const Elf32_Shdr *symtab = NULL;
  const Elf32_Shdr *strtab = NULL;
  for (size_t i = 0; i < sh_num; i++) {
    if (sh[i].sh_type == SHT_SYMTAB) {
      symtab = &sh[i];
      if (symtab->sh_link < sh_num) strtab = &sh[symtab->sh_link];
      break;
    }
  }
  if (!symtab || !strtab || strtab->sh_size == 0) {
    free(sh);
    return false;
  }

  char *str_buf = (char *)malloc(strtab->sh_size);
  if (!str_buf) {
    free(sh);
    return false;
  }
  if (!load_blob(fp, strtab->sh_offset, str_buf, strtab->sh_size)) {
    free(str_buf);
    free(sh);
    return false;
  }

  size_t nentry = symtab->sh_size / sizeof(Elf32_Sym);
  Elf32_Sym *sym = (Elf32_Sym *)malloc(symtab->sh_size);
  if (!sym) {
    free(str_buf);
    free(sh);
    return false;
  }
  if (!load_blob(fp, symtab->sh_offset, sym, symtab->sh_size)) {
    free(sym);
    free(str_buf);
    free(sh);
    return false;
  }

  size_t cnt = 0;
  for (size_t i = 0; i < nentry; i++) {
    if (ELF32_ST_TYPE(sym[i].st_info) != STT_FUNC) continue;
    if (sym[i].st_size == 0) continue;
    if (sym[i].st_name >= strtab->sh_size) continue;
    cnt++;
  }

  func_sym_t *out = (func_sym_t *)malloc(cnt * sizeof(func_sym_t));
  if (cnt > 0 && !out) {
    free(sym);
    free(str_buf);
    free(sh);
    return false;
  }

  size_t idx = 0;
  for (size_t i = 0; i < nentry; i++) {
    if (ELF32_ST_TYPE(sym[i].st_info) != STT_FUNC) continue;
    if (sym[i].st_size == 0) continue;
    if (sym[i].st_name >= strtab->sh_size) continue;
    out[idx].addr = sym[i].st_value;
    out[idx].size = sym[i].st_size;
    out[idx].name = str_buf + sym[i].st_name;
    idx++;
  }

  free(sym);
  free(sh);
  g_syms = out;
  g_nsym = idx;
  g_strtab = str_buf;
  return true;
}

static bool parse_symtab64(FILE *fp, const Elf64_Ehdr *eh) {
  size_t sh_num = eh->e_shnum;
  size_t shdr_bytes = (size_t)eh->e_shentsize * sh_num;
  Elf64_Shdr *sh = (Elf64_Shdr *)malloc(shdr_bytes);
  if (!sh) return false;
  if (!load_blob(fp, eh->e_shoff, sh, shdr_bytes)) {
    free(sh);
    return false;
  }

  const Elf64_Shdr *symtab = NULL;
  const Elf64_Shdr *strtab = NULL;
  for (size_t i = 0; i < sh_num; i++) {
    if (sh[i].sh_type == SHT_SYMTAB) {
      symtab = &sh[i];
      if (symtab->sh_link < sh_num) strtab = &sh[symtab->sh_link];
      break;
    }
  }
  if (!symtab || !strtab || strtab->sh_size == 0) {
    free(sh);
    return false;
  }

  char *str_buf = (char *)malloc(strtab->sh_size);
  if (!str_buf) {
    free(sh);
    return false;
  }
  if (!load_blob(fp, strtab->sh_offset, str_buf, strtab->sh_size)) {
    free(str_buf);
    free(sh);
    return false;
  }

  size_t nentry = symtab->sh_size / sizeof(Elf64_Sym);
  Elf64_Sym *sym = (Elf64_Sym *)malloc(symtab->sh_size);
  if (!sym) {
    free(str_buf);
    free(sh);
    return false;
  }
  if (!load_blob(fp, symtab->sh_offset, sym, symtab->sh_size)) {
    free(sym);
    free(str_buf);
    free(sh);
    return false;
  }

  size_t cnt = 0;
  for (size_t i = 0; i < nentry; i++) {
    if (ELF64_ST_TYPE(sym[i].st_info) != STT_FUNC) continue;
    if (sym[i].st_size == 0) continue;
    if (sym[i].st_name >= strtab->sh_size) continue;
    cnt++;
  }

  func_sym_t *out = (func_sym_t *)malloc(cnt * sizeof(func_sym_t));
  if (cnt > 0 && !out) {
    free(sym);
    free(str_buf);
    free(sh);
    return false;
  }

  size_t idx = 0;
  for (size_t i = 0; i < nentry; i++) {
    if (ELF64_ST_TYPE(sym[i].st_info) != STT_FUNC) continue;
    if (sym[i].st_size == 0) continue;
    if (sym[i].st_name >= strtab->sh_size) continue;
    out[idx].addr = sym[i].st_value;
    out[idx].size = sym[i].st_size;
    out[idx].name = str_buf + sym[i].st_name;
    idx++;
  }

  free(sym);
  free(sh);
  g_syms = out;
  g_nsym = idx;
  g_strtab = str_buf;
  return true;
}

void ftrace_init(const char *elf_path) {
  ftrace_reset();
  if (!elf_path) {
    Log("ftrace: no ELF provided, skip symbol resolving");
    return;
  }

  FILE *fp = fopen(elf_path, "rb");
  if (!fp) {
    Log("ftrace: can not open ELF file %s", elf_path);
    return;
  }

  unsigned char ident[EI_NIDENT];
  if (!load_blob(fp, 0, ident, sizeof(ident))) {
    Log("ftrace: failed to read ELF ident from %s", elf_path);
    fclose(fp);
    return;
  }
  if (memcmp(ident, ELFMAG, SELFMAG) != 0 || ident[EI_DATA] != ELFDATA2LSB) {
    Log("ftrace: unsupported ELF format in %s", elf_path);
    fclose(fp);
    return;
  }

  bool ok = false;
  if (ident[EI_CLASS] == ELFCLASS32) {
    Elf32_Ehdr eh;
    if (load_blob(fp, 0, &eh, sizeof(eh))) {
      ok = parse_symtab32(fp, &eh);
    }
  } else if (ident[EI_CLASS] == ELFCLASS64) {
    Elf64_Ehdr eh;
    if (load_blob(fp, 0, &eh, sizeof(eh))) {
      ok = parse_symtab64(fp, &eh);
    }
  }

  fclose(fp);
  if (!ok) {
    ftrace_reset();
    Log("ftrace: failed to parse symbol table from %s", elf_path);
    return;
  }

  qsort(g_syms, g_nsym, sizeof(func_sym_t), cmp_by_addr);
  Log("ftrace: loaded %zu function symbols from %s", g_nsym, elf_path);
}

static const func_sym_t *ftrace_lookup(vaddr_t addr) {
  uint64_t x = (uint64_t)addr;
  for (size_t i = 0; i < g_nsym; i++) {
    uint64_t l = g_syms[i].addr;
    uint64_t r = l + g_syms[i].size;
    if (x >= l && x < r) return &g_syms[i];
  }
  return NULL;
}

static const char *name_or_q(const func_sym_t *sym) {
  return sym ? sym->name : "???";
}

// static void ftrace_print_indent(void) {
//   for (int i = 0; i < g_depth; i++) {
//     putchar(' ');
//     putchar(' ');
//   }
// }

void ftrace_on_call(vaddr_t pc, vaddr_t target) {
  if (!ftrace_check_cond(pc, target)) return;
  const func_sym_t *callee = ftrace_lookup(target);
  // ftrace_print_indent();
  // printf(FMT_WORD ": call [%s@" FMT_WORD "]\n",
  //        (word_t)pc, name_or_q(callee), (word_t)target);
  log_write(FMT_WORD ": call [%s@" FMT_WORD "]\n",
         (word_t)pc, name_or_q(callee), (word_t)target);
  g_depth++;
}

void ftrace_on_ret(vaddr_t pc) {
  if (!ftrace_check_cond(pc, 0)) return;
  if (g_depth > 0) g_depth--;
  const func_sym_t *cur = ftrace_lookup(pc);
  // ftrace_print_indent();
  // printf(FMT_WORD ": ret [%s]\n", (word_t)pc, name_or_q(cur));
  log_write(FMT_WORD ": ret [%s]\n", (word_t)pc, name_or_q(cur));
}

#endif
