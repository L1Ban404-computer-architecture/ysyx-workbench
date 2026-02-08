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

#endif // PIP_STAGE_H