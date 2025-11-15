#ifndef __PROCESSOR_H__
#define __PROCESSOR_H__

#include "info.h"

void init_processor(char *, char *);
void processor_exec_once();
void isa_reg_display();
void close_processor();

#endif