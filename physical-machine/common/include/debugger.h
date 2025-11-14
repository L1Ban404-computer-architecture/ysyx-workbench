#include "common.h"
#include "engine.h"
#include "isa.h"
#include <stdint.h>

#ifndef __DEBUGGER_H__
#define __DEBUGGER_H__

void init_sdb(char *, MachineInfo *);
void init_trace(char *, char *, MachineInfo *);
void init_difftest(char *, int, MachineInfo *);

void sdb_mainloop();
void sdb_wp_check();
void trace_step();
void difftest_step();

void close_trace();

#endif