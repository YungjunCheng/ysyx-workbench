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

#include "sdb.h"
#include "watchpoint.h"
#include "expr.h"

#define NR_WP 32

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;
  char expr[128];
  word_t old_val;

} WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}

/* Allocate a new watchpoint from the free list */
static WP* new_wp() {
  if (free_ == NULL) {
    printf("Error: no free watchpoint\n");
    return NULL;
  }

  WP *wp = free_;
  free_ = free_->next;
  wp->next = NULL;
  return wp;
}

/* Return a used watchpoint back to the free list */
static void free_wp(WP *wp) {
  if (wp == NULL) return;

  // Remove from the in-use list
  if (head == wp) {
    head = wp->next;
  } else {
    WP *prev = head;
    while (prev && prev->next != wp) {
      prev = prev->next;
    }
    if (prev) {
      prev->next = wp->next;
    }
  }

  // Push into the free list
  wp->next = free_;
  free_ = wp;
}

/* Check whether any watchpoint's value has changed */
bool check_wp() {
  WP *wp = head;
  bool changed = false;

  while (wp) {
    bool success = true;
    word_t new_val = expr(wp->expr, &success);

    if (success && new_val != wp->old_val) {
      printf("Watchpoint %d: %s\n", wp->NO, wp->expr);
      printf("Old value = %u (0x%08x)\n", wp->old_val, wp->old_val);
      printf("New value = %u (0x%08x)\n", new_val, new_val);
      wp->old_val = new_val;
      changed = true;
    }
    wp = wp->next;
  }

  return changed;
}

/* Set a watchpoint */
WP* set_watchpoint(char *e) {
  if (strlen(e) >= 128) {
    printf("Error: expression too long\n");
    return NULL;
  }

  WP *wp = new_wp();
  if (wp == NULL) return NULL;

  bool success = true;
  word_t val = expr(e, &success);
  if (!success) {
    printf("Error: invalid expression\n");
    free_wp(wp);
    return NULL;
  }

  strcpy(wp->expr, e);
  wp->old_val = val;

  // Add to the in-use list
  wp->next = head;
  head = wp;

  printf("Set watchpoint %d: %s\n", wp->NO, wp->expr);
  return wp;
}

/* Delete watchpoint */
bool delete_watchpoint(int NO) {
  WP *wp = head;
  while (wp) {
    if (wp->NO == NO) {
      printf("Delete watchpoint %d: %s\n", wp->NO, wp->expr);
      free_wp(wp);
      return true;
    }
    wp = wp->next;
  }
  return false;
}

/* Print all watchpoints */
void list_watchpoint() {
  if (head == NULL) {
    printf("No watchpoints set\n");
    return;
  }

  printf("Watchpoints:\n");
  WP *wp = head;
  while (wp) {
    printf("  %d: %s = %u (0x%08x)\n",
           wp->NO, wp->expr, wp->old_val, wp->old_val);
    wp = wp->next;
  }
}
