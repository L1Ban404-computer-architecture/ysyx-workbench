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
  uint16_t ifcost;
  uint16_t lscost;
  uint8_t idcost;
  uint8_t excost;
  uint8_t wbcost;
  InstType inst_type;
  bool endflag;

private:
  std::ofstream log_file_;
  bool log_open_;
};

extern PipStage *pip;