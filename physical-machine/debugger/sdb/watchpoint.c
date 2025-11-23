/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 *PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 *KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 *NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/
#include <debugger.h>

uint32_t expr(char *e, bool *success);

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;
  char *expr;
} WP;
#define NR_WP 32

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;
static uint32_t result[NR_WP];

char *copy_string(const char *src) {
  size_t len = strlen(src);
  char *copy = (char *)malloc(len + 1);
  if (copy == NULL) {
    return NULL;
  }
  strcpy(copy, src);
  return copy;
}

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}

bool sdb_check_bp(DebugInfo *info) {
  WP *wp = head;
  bool success;
  while (wp != NULL) {
    uint32_t result0 = result[wp->NO];
    result[wp->NO] = expr(wp->expr, &success);
    if (info && result0 != result[wp->NO]) {
      printf("Pauses due to triggering the watchpoint at pc = " FMT_WORD "\n",
             info->s->pc);
      printf("%s : %u->%u\n", wp->expr, result0, result[wp->NO]);
      return true;
    }
    wp = wp->next;
  }
  return false;
}

void watchpoint_display() {
  sdb_check_bp(NULL);
  printf("%-*s%-*s%s\n", 5, "NO", 10, "Value", "expr");
  WP *wp = head;
  while (wp) {
    printf("%-*u%-*u%s\n", 10, wp->NO, 0, result[wp->NO], wp->expr);
    wp = wp->next;
  }
  return;
}

bool new_wp(char *expr) {
  if (!free_) {
    printf("Watchpoints are full\n");
    return false;
  }

  if (!head) {
    head = free_;
    free_ = free_->next;
    head->next = NULL;
    head->expr = copy_string(expr);
    watchpoint_display();
    return true;
  }

  WP *wp = head;
  while (wp->next)
    wp = wp->next;
  wp->next = free_;
  free_ = free_->next;
  wp = wp->next;
  wp->next = NULL;
  wp->expr = copy_string(expr);
  watchpoint_display();
  return true;
}

bool free_wp(int NO) {
  WP *wp0, *wp = head;
  if (!wp) {
    printf("empty wp_pool\n");
    return false;
  }
  if (wp->NO == NO) {
    head = wp->next;
    wp->next = free_;
    free(wp->expr);
    free_ = wp;
    watchpoint_display();
    return true;
  }
  wp0 = head;
  while (wp != NULL) {
    wp = wp0->next;
    if (wp->NO == NO) {
      wp0->next = wp->next;
      wp->next = free_;
      free(wp->expr);
      free_ = wp;
      watchpoint_display();
      return true;
    }
    wp0 = wp;
  }
  printf("No existent monitoring point.\n");
  return false;
}
