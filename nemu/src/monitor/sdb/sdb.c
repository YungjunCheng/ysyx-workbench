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

#include <limits.h>
#include <errno.h>

#include <isa.h>
#include <cpu/cpu.h>
#include <memory/vaddr.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "sdb.h"
#include "expr.h"
#include "watchpoint.h"
#include <utils.h>

static int is_batch_mode = false;

void init_regex();
void init_wp_pool();

/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_help(char *args);
static int cmd_c(char *args);
static int cmd_q(char *args);
static int cmd_si(char *args);
static int cmd_info(char *args);
static int cmd_x(char *args);
static int cmd_p(char *args);
static int cmd_w(char *args);
static int cmd_d(char *args);

static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c",    "Resume the execution of the program", cmd_c },
  { "q",    "Exit NEMU", cmd_q },
  { "si",   "Execute N instructions one at a time (default 1) and pause after each instruction", cmd_si },
  { "info", "Display the program's current status", cmd_info },
  { "x",    "Display N consecutive 4-byte values starting from the address given by EXPR", cmd_x },
  { "p",    "Evaluate the expression EXPR and print its value", cmd_p },
  { "w",    "Set a watchpoint at the address specified by EXPR", cmd_w },
  { "d",    "Delete a watchpoit with the given number N", cmd_d },

  /* TODO: Add more commands */

};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}


static int cmd_q(char *args) {
  nemu_state.state = NEMU_QUIT;
  return -1;
}

static int cmd_si(char *args) {
  char *arg = strtok(NULL , " ");
  int steps = 1;  // default 1

  if (arg) {
    char *endptr;
    errno = 0;
    long val = strtol(arg, &endptr, 10);

    if (errno != 0 || *endptr != '\0' || val <= 0 || val > INT_MAX) {
      printf("Error: Invalid argument '%s'. Usage: si [N]\n", arg);
        return 0;
      }
      steps = (int)val;
    }

    if (strtok(NULL, " ") != NULL) {
        printf("Error: Extra argument. Usage: si [N]\n");
        return 0;
    }

  cpu_exec(steps);
  return 0;
}

static int cmd_info(char *args) {
  char *arg = strtok(args, " ");

  if (arg == NULL) {
    printf("Error: missing subcommand. Usage: info w or info r\n");
    return 0;
  }

  if (strtok(NULL, " ") != NULL) {
    printf("Error: too many arguments. Usage: info w or info r\n");
    return 0;
  }

  if (strcmp(arg, "r") == 0) {
    isa_reg_display();
    return 0;
  }
  else if (strcmp(arg, "w") == 0) {
    list_watchpoint();
    return 0;
  }
  else {
    printf("Error: invalid arguments '%s'. Please use w or r\n", arg);
    return 0;
  }

  return 0;
}


static int cmd_x(char *args) {
  if (args == NULL) {
    printf("Usage: x N EXPR\n");
    return 0;
  }

  char *n_str = strtok(args, " ");
  char *expr = strtok(NULL, " ");

  if (n_str == NULL || expr == NULL) {
    printf("Usage: x N EXPR\n");
    return 0;
  }

  char *endptr;
  long n = strtol(n_str, &endptr, 10);
  if (*endptr != '\0' || n <= 0) {
    printf("Error: invalid count '%s'\n", n_str);
    return 0;
  }

  vaddr_t addr = strtoul(expr, &endptr, 0);
  if (*endptr != '\0') {
    printf("Error: invalid address '%s'\n", expr);
    return 0;
  }

  for (long i = 0; i < n; i++) {
    vaddr_t a = addr + i * 4;
    if (i % 4 == 0) {
      printf(ANSI_FMT("0x%08x", ANSI_FG_BLUE) ": ", a);
    }
    printf("0x%08x ", vaddr_read(a, 4));
    if (i % 4 == 3 || i == n - 1) {
      printf("\n");
    }
  }

  return 0;
}

static int cmd_p(char *args) {
  if (args == NULL || *args == '\0') {
    printf("Error: Missing expression. Usage: p EXPR\n");
    return 0;
  }

  bool success = true;
  word_t result = expr(args, &success);

  if (success) {
    printf("%u (0x%08x)\n", result, result);
  } else {
    printf("Error: Invalid expression '%s'\n", args);
  }

  return 0;
}

static int cmd_w(char *args) {
  if (args == NULL || *args == '\0') {
    printf("Error: Missing expression. Usage: w EXPR\n");
    return 0;
  }

  set_watchpoint(args);
  return 0;
}

static int cmd_d(char *args) {
  if (args == NULL || *args == '\0') {
    printf("Error: Missing watchpoint number. Usage: d N\n");
    return 0;
  }

  char *endptr;
  int NO = strtol(args, &endptr, 10);
  if (*endptr != '\0' || NO < 0 || NO >= 32) {
    printf("Error: Invalid watchpoint number '%s'\n", args);
    return 0;
  }

  if (!delete_watchpoint(NO)) {
    printf("Error: Watchpoint %d does not exist\n", NO);
  }
  return 0;
}

void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}
