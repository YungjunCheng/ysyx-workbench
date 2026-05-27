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

#include <common.h>

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();

#ifdef TEST_EXP
#include <expr.h>
#ifndef TEST_EXP_INPUT
#define TEST_EXP_INPUT "tools/gen-expr/input"
#endif
#define MAX_LINE_LEN 65536

static int test_expr_main(void) {
  FILE *fp = fopen(TEST_EXP_INPUT, "r");
  if (fp == NULL) {
    perror("Failed to open input file");
    return 1;
  }

  char line[MAX_LINE_LEN];
  int lineno = 0;

  while (fgets(line, sizeof(line), fp) != NULL) {
    lineno++;
    if (strlen(line) < 3) continue;

    uint32_t expected = 0;
    char expr_buf[MAX_LINE_LEN];

    // Match Format : <expected> p <expression>
    int matched = sscanf(line, "%u p %[^\n]", &expected, expr_buf);
    if (matched != 2) {
      fprintf(stderr, "Invalid format at line %d: %s", lineno, line);
      continue;
    }

    bool success = true;
    uint32_t result = expr(expr_buf, &success);
    if (!success) {
      printf("Line %d: Failed to evaluate expression: %s\n", lineno, expr_buf);
    } else if (result != expected) {
      printf("Line %d: Wrong result. Expected: %u, Got: %u, Expr: %s\n",
             lineno, expected, result, expr_buf);
    } else {
      printf("Line %d: OK. Result: %u, Expr: %s\n", lineno, result, expr_buf);
    }
  }

  fclose(fp);
  return 0;
}
#endif

int main(int argc, char *argv[]) {
  /* Initialize the monitor. */
#ifdef CONFIG_TARGET_AM
  am_init_monitor();
#else
  init_monitor(argc, argv);
#endif

#ifdef TEST_EXP
  return test_expr_main();
#endif

  /* Start engine. */
  engine_start();

  return is_exit_status_bad();
}
