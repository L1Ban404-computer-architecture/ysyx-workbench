#ifndef __AMTYPES_H__
#define __AMTYPES_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Memory area for [@start, @end)
typedef struct {
  void *start, *end;
} Area;

#endif
