#include "common.h"
#include "info.h"
#include <stdint.h>

#ifndef __DEBUGGER_H__
#define __DEBUGGER_H__

void init_sdb(char *);
void init_trace(char *, char *);
void init_difftest(char *, int);

void sdb_mainloop();
void sdb_wp_check();
void trace_step();
void difftest_step();

void close_trace();

#endif