#ifndef __MONITOR_FTRACE_H__
#define __MONITOR_FTRACE_H__

#include <common.h>

#ifdef CONFIG_FTRACE

void ftrace_init(const char *elf_path);
void ftrace_on_call(vaddr_t pc, vaddr_t target);
void ftrace_on_ret(vaddr_t pc);

#else

static inline void ftrace_init(const char *elf_path) { (void)elf_path; }
static inline void ftrace_on_call(vaddr_t pc, vaddr_t target) {
  (void)pc;
  (void)target;
}
static inline void ftrace_on_ret(vaddr_t pc) { (void)pc; }

#endif

#endif
