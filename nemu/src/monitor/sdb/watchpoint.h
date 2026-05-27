#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include <common.h>

typedef struct watchpoint WP;

WP* set_watchpoint(char *e);
bool delete_watchpoint(int NO);
void list_watchpoint();
bool check_wp();
void init_wp_pool();

#endif
