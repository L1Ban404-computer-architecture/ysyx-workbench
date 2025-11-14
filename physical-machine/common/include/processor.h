#ifndef __PROCESSOR_H__
#define __PROCESSOR_H__

#include "engine.h"

void init_processor(char *, MachineInfo *);
void processor_exec_once();
void isa_reg_display();
void close_processor();

#endif