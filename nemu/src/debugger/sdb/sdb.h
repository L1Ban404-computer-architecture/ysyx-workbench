#include <common.h>
void watchpoint_display();
uint32_t expr(char *e, bool *success);
bool new_wp(char *expr);
bool free_wp(int NO);