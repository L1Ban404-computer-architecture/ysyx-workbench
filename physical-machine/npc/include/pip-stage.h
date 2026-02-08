#include <common.h>
#include <cstdint>
typedef struct {
  uint64_t cyclesbegin;
  uint32_t pc;
  uint32_t inst;
  uint16_t ifcost;
  uint16_t lscost;
  uint8_t idcost;
  uint8_t excost;
  uint8_t wbcost;
  bool endflag;
} pip_stage;

extern pip_stage pip_stages;