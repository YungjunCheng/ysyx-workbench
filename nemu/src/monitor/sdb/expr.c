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
#include <limits.h>
#include "expr.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>

enum {
  TK_NOTYPE = 256,

  TK_ADD,    // +
  TK_SUB,    // -
  TK_MUL,    // *
  TK_DIV,    // /

  TK_LPAREN, // (
  TK_RPAREN, // )

  TK_DEC,    // decimal
  TK_HEX,    // hexadecimal
  TK_REG,    // registers

  TK_EQ,     // ==
  TK_NEQ,    // !=
  TK_AND,    // &&

  TK_DEREF,  // pointer dereference
  TK_NEG,    // unary minus
  /* TODO: Add more token types */

};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},        // spaces
  {"\\+", TK_ADD},          // plus
  {"\\-", TK_SUB},          // minus
  {"\\*", TK_MUL},          // multiply
  {"\\/", TK_DIV},          // divide
  {"\\(", TK_LPAREN},       // left parentheses
  {"\\)", TK_RPAREN},       // right parentheses
  {"\\$[a-zA-Z][a-zA-Z0-9]*", TK_REG},  // registers
  {"0x[0-9a-fA-F]+", TK_HEX},  // hexadecimal number
  {"[0-9]+", TK_DEC},       // decimal number
  {"==", TK_EQ},            // logical equal
  {"!=", TK_NEQ},           // logical not equal
  {"&&", TK_AND},           // logical and

};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

#define MAX_TOKENS 256

static Token tokens[MAX_TOKENS] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

         Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
          i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          case TK_NOTYPE: break;
          case TK_DEC:
          case TK_ADD:
          case TK_SUB:
          case TK_MUL:
          case TK_DIV:
          case TK_LPAREN:
          case TK_RPAREN:
          case TK_EQ:
          case TK_NEQ:
          case TK_AND:
          case TK_HEX:
          case TK_REG:
                      if (nr_token >= MAX_TOKENS) {
                        printf("Error: Too many tokens\n");
                        return false;
                      }
                      tokens[nr_token].type = rules[i].token_type;
                      strncpy(tokens[nr_token].str, substr_start, substr_len);
                      tokens[nr_token].str[substr_len] = '\0';
                      nr_token++;
                      break;
          default:
                      printf("Error: Unhandled token type %d\n", rules[i].token_type);
                      return false;
        }

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  /* Post-processing: disambiguate unary operators */
  for (int i = 0; i < nr_token; i++) {
    if (tokens[i].type == TK_SUB && (i == 0 ||
         (tokens[i - 1].type != TK_DEC && tokens[i - 1].type != TK_HEX &&
          tokens[i - 1].type != TK_REG && tokens[i - 1].type != TK_RPAREN))) {
      tokens[i].type = TK_NEG;
    }
    if (tokens[i].type == TK_MUL && (i == 0 ||
         (tokens[i - 1].type != TK_DEC && tokens[i - 1].type != TK_HEX &&
          tokens[i - 1].type != TK_REG && tokens[i - 1].type != TK_RPAREN))) {
      tokens[i].type = TK_DEREF;
    }
  }

  return true;
}

word_t vaddr_read(vaddr_t, int);
word_t isa_reg_str2val(const char *, bool *);

static int get_priority(int token_type) {
  switch (token_type) {
    case TK_AND:    return 0;
    case TK_EQ:
    case TK_NEQ:    return 1;
    case TK_ADD:
    case TK_SUB:    return 2;
    case TK_MUL:
    case TK_DIV:    return 3;
    case TK_DEREF:
    case TK_NEG:    return 4;
    default:        return -1;
  }
}

static bool check_parentheses(int p, int q) {
  if (tokens[p].type != TK_LPAREN || tokens[q].type != TK_RPAREN) {
    return false;
  }

  int count = 0;
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == TK_LPAREN) {
      count++;
    } else if (tokens[i].type == TK_RPAREN) {
      count--;
     if (count < 0) {
        return false;
     }
     if (count == 0 && i != q) {
        return false;
     }
    }
  }
  return count == 0;
}

static int find_main_op(int p, int q) {
  int main_op = -1;
  int min_priority = INT_MAX;
  int bracket_level = 0;

  /* Scan right-to-left for left-to-right associativity */
  for (int i = q; i >= p; i--) {
    if (tokens[i].type == TK_RPAREN) {
      bracket_level++;
    } else if (tokens[i].type == TK_LPAREN) {
      bracket_level--;
      if (bracket_level < 0) {
        return -1;
      }
    }

    if (bracket_level != 0) continue;

    int priority = get_priority(tokens[i].type);
    if (priority == -1) continue;

    if (priority < min_priority) {
      min_priority = priority;
      main_op = i;
    }
  }

  if (main_op == -1 || bracket_level != 0) {
    return -1;
  }

  return main_op;
}

static word_t eval(int p, int q, bool *success) {
  if (!*success) return 0;

  if (p > q) {
    *success = false;
    return 0;
  }
  else if (p == q) {
    word_t val = 0;
    switch (tokens[p].type) {
      case TK_DEC:
        val = strtoul(tokens[p].str, NULL, 10);
        break;
      case TK_HEX:
        val = strtoul(tokens[p].str, NULL, 16);
        break;
      case TK_REG:
        bool reg_success = true;
        val = isa_reg_str2val(tokens[p].str + 1, &reg_success);
        if (!reg_success) {
          printf("Error: Invalid register name '%s'\n", tokens[p].str);
          *success = false;
          return 0;
        }
        break;
      default:
        *success = false;
        return 0;
    }
    return val;
  }
  else if (check_parentheses(p, q) == true) {
    return eval(p + 1, q - 1, success);
  }
  else {
    int op = find_main_op(p, q);
    if (op < 0) {
      *success = false;
      return 0;
    }

    word_t val1 = 0;
    if (tokens[op].type != TK_DEREF && tokens[op].type != TK_NEG) {
      val1 = eval(p, op - 1, success);
      if (!*success) return 0;
    }

    word_t val2 = eval(op + 1, q, success);
    if (!*success) return 0;

    switch (tokens[op].type) {
      case TK_ADD: return val1 + val2;
      case TK_SUB: return val1 - val2;
      case TK_MUL: return val1 * val2;
      case TK_DIV:
        if (val2 == 0) {
          printf("Error: The divisor cannot be 0\n");
          *success = false;
          return 0;
        }
        return val1 / val2;
      case TK_EQ:  return val1 == val2;
      case TK_NEQ: return val1 != val2;
      case TK_AND: return val1 && val2;
      case TK_DEREF: return vaddr_read(val2, 4);
      case TK_NEG:  return -val2;
      default: assert(0);
    }
  }
}

word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  return eval(0, nr_token - 1, success);
}
