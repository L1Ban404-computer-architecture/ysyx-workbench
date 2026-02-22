#ifndef PIP_STAGE_H
#define PIP_STAGE_H

#include <common.h>
#include <cstdint>
#include <fstream>
#include <string>

class PipStage {
public:
  enum class InstType : uint8_t { Compute, Load, Store, Branch, Jump, Other };

  PipStage();

  void openLog(const std::string &path);
  void updateLog();
  void closeLog();
  void updatecnt();

  static InstType decodeInstType(uint32_t inst);

  uint64_t cyclesbegin;
  uint32_t pc;
  uint32_t inst;
  uint32_t ifcost;
  uint32_t lscost;
  uint32_t idcost;
  uint32_t excost;
  uint32_t wbcost;
  InstType inst_type;
  bool endflag;

private:
  std::ofstream log_file_;
};

extern PipStage *pip;

extern uint64_t instcnt;
extern uint64_t cycles;
extern uint64_t type_cnts[6];
extern uint64_t type_stage_cycles[6][5];

#endif // PIP_STAGE_H