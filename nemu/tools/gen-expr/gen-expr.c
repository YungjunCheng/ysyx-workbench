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

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>
#include <stdbool.h>

// this should be enough
static char buf[65536] = {};
static int buf_pos = 0;
static char code_buf[65536 + 128] = {}; // a little larger than `buf`
static char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

#define MAX_DEPTH 15

static void gen_rand_expr(int depth);
static void gen_num();
static void gen_rand_space();
static void gen_rand_op();
static void gen_rand_expr_wrapper();

int main(int argc, char *argv[]) {
  int seed = time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  int i;
  for (i = 0; i < loop; i ++) {
    gen_rand_expr_wrapper();

    sprintf(code_buf, code_format, buf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc /tmp/.code.c -o /tmp/.expr");
    if (ret != 0) continue;

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    unsigned result;
    ret = fscanf(fp, "%u", &result);
    pclose(fp);

    printf("%u p %s\n", result, buf);
  }
  return 0;
}

static void gen_num() {
  if (rand() % 2 == 0) {
    buf_pos += sprintf(buf + buf_pos, "%u", rand() % 1000);  // decimal
  } else {
    buf_pos += sprintf(buf + buf_pos, "0x%x", rand() % 0xFFF);  // hex
  }
}

static void gen_rand_space() {
  int n = rand() % 4;
  for (int i = 0; i < n; i++) {
    buf[buf_pos++] = ' ';
  }
}

static void gen_rand_op() {
  const char ops[] = {'+', '-', '*', '/'};
  gen_rand_space();
  buf[buf_pos++] = ops[rand() % 4];
  gen_rand_space();
}

static void gen_rand_expr(int depth) {
  if (depth > MAX_DEPTH) {
    gen_num();
    return;
  }

  switch (rand() % 3) {
    case 0:
      gen_num();
      break;
    case 1:
      gen_rand_space();
      buf[buf_pos++] = '(';
      gen_rand_expr(depth + 1);
      buf[buf_pos++] = ')';
      gen_rand_space();
      break;
    default:
      gen_rand_expr(depth + 1);
      gen_rand_op();
      gen_rand_expr(depth + 1);
      break;
  }
}

static void gen_rand_expr_wrapper() {
  buf_pos = 0;
  gen_rand_expr(0);
  buf[buf_pos] = '\0';
}
