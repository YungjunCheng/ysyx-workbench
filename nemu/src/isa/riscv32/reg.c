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

#include <isa.h>
#include "local-include/reg.h"

const char *regs[] = {
  "$0", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
  "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
  "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
  "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"
};

void isa_reg_display() {
  // PC
  printf(ANSI_FMT("PC", ANSI_BG_BLUE ANSI_FG_WHITE) "\t0x%08x\t%u\n", cpu.pc, cpu.pc);

  for (int i = 0; i < ARRLEN(regs); i++) {
    const char *name = regs[i];
    const char *fg, *bg;

    switch (i) {
      case 0:                     fg = ANSI_FG_WHITE; bg = ANSI_BG_BLACK;  break; // $0
      case 1:                     fg = ANSI_FG_WHITE; bg = ANSI_BG_RED;    break; // ra
      case 2: case 8:             fg = ANSI_FG_WHITE; bg = ANSI_BG_GREEN;  break; // sp, s0
      case 3: case 4:             fg = ANSI_FG_CYAN;  bg = "";             break; // gp, tp
      case 5: case 6: case 7:
      case 28: case 29: case 30: case 31:
                                  fg = ANSI_FG_RED;   bg = "";             break; // t0-t6
      case 10: case 11: case 12: case 13:
      case 14: case 15: case 16: case 17:
                                  fg = ANSI_FG_YELLOW; bg = "";            break; // a0-a7
      default:                    fg = ANSI_FG_BLUE;  bg = "";             break; // s1-s11
    }

    printf("%s%s%-4s" ANSI_NONE "\t0x%08x\t%u\n", bg, fg, name, cpu.gpr[i], cpu.gpr[i]);
  }
}

word_t isa_reg_str2val(const char *s, bool *success) {
  const char *name = s;

  // Strip '$' prefix if present
  if (name[0] == '$') name++;

  // Check for PC
  if (strcmp(name, "pc") == 0) {
    *success = true;
    return cpu.pc;
  }

  // Check for general purpose registers
  for (int i = 0; i < ARRLEN(regs); i++) {
    const char *reg_name = regs[i];
    // Strip '$' from register name if present (e.g., "$0")
    if (reg_name[0] == '$') reg_name++;

    if (strcmp(name, reg_name) == 0) {
      *success = true;
      return cpu.gpr[i];
    }
  }

  *success = false;
  return 0;
}
