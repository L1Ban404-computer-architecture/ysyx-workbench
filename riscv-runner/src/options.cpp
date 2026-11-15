#include "options.h"

#include <getopt.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "rv_contract.h"

namespace {

enum LongOption {
  kOptDut = 256,
  kOptImage,
  kOptRef,
  kOptSdb,
  kOptLogDir,
  kOptMTrace,
  kOptInstTrace,
  kOptTraceReg,
  kOptTraceMem,
};

bool ParseU64(const char *text, uint64_t *out) {
  if (text[0] == '-') return false;
  errno = 0;
  char *end = nullptr;
  const unsigned long long value = std::strtoull(text, &end, 0);
  if (errno != 0 || end == text || *end != '\0') return false;
  *out = static_cast<uint64_t>(value);
  return true;
}

bool ParseSwitch(const char *text, bool *out) {
  if (text == nullptr || std::strcmp(text, "1") == 0 ||
      std::strcmp(text, "y") == 0 || std::strcmp(text, "yes") == 0 ||
      std::strcmp(text, "true") == 0 || std::strcmp(text, "on") == 0) {
    *out = true;
    return true;
  }
  if (std::strcmp(text, "0") == 0 || std::strcmp(text, "n") == 0 ||
      std::strcmp(text, "no") == 0 || std::strcmp(text, "false") == 0 ||
      std::strcmp(text, "off") == 0) {
    *out = false;
    return true;
  }
  return false;
}

bool ParseRegisterTarget(const char *text, TraceRegisterTarget *out) {
  out->name = text;
  if (out->name == "pc") {
    out->kind = TraceRegisterTarget::Kind::kPc;
    out->index = 0;
    return true;
  }
  if (out->name.size() < 2 || out->name[0] != 'x') return false;

  const std::string digits = out->name.substr(1);
  if (digits.find_first_not_of("0123456789") != std::string::npos) {
    return false;
  }
  const unsigned long index = std::strtoul(digits.c_str(), nullptr, 10);
  if (index >= CONFIG_GPR_COUNT) {
    return false;
  }
  out->kind = TraceRegisterTarget::Kind::kGpr;
  out->index = static_cast<uint32_t>(index);
  return true;
}

bool ParseMemTarget(const char *text, TraceMemoryTarget *out) {
  // 支持 ADDR 或 ADDR,N；N 表示字节长度，不是结束地址。
  const char *comma = std::strchr(text, ',');
  std::string addr_text;
  std::string size_text;
  if (comma == nullptr) {
    addr_text = text;
  } else {
    addr_text.assign(text, static_cast<size_t>(comma - text));
    size_text = comma + 1;
  }

  // 地址字段必填。
  if (addr_text.empty()) return false;
  uint64_t addr = 0;
  if (!ParseU64(addr_text.c_str(), &addr)) return false;

  uint64_t size = 1;
  if (comma != nullptr) {
    // 出现逗号时，逗号后的长度也必须显式给出。
    if (size_text.empty()) return false;
    // strtoull 会把负数字符串转换成很大的无符号值，这里主动拒绝。
    if (size_text[0] == '-') return false;
    if (!ParseU64(size_text.c_str(), &size)) return false;
    if (size == 0) return false;
  }

  constexpr uint64_t kRv32AddressSpaceSize = uint64_t{1} << 32;
  if (addr >= kRv32AddressSpaceSize ||
      size > kRv32AddressSpaceSize - addr) {
    return false;
  }
  out->begin = addr;
  out->end = addr + size;
  return true;
}

}  // namespace

void PrintUsage(const char *prog) {
  std::printf(
      "Usage: %s --dut DUT_SO --image IMAGE [OPTION...]\n\n"
      "Required:\n"
      "  --dut=PATH             DUT shared object\n"
      "  --image=PATH           raw image file\n\n"
      "Options:\n"
      "  --ref=PATH             enable DiffTest with reference shared object\n"
      "  --log-dir=DIR          unified log/artifact directory, default logs\n"
      "  --sdb[=BOOL]           enter simple debugger\n"
      "  --trace-reg=REG        trace retired PC/GPR writes (repeatable)\n"
      "  --trace-mem=ADDR[,N]   trace retired memory accesses touching N bytes (repeatable)\n"
      "  --mtrace[=BOOL]        write retired load/store addresses to LOG_DIR/runner-mtrace.bin\n"
      "  --insttrace[=BOOL]     write retired instructions to LOG_DIR/runner-insttrace.bin\n"
      "  -h, --help             show this help\n",
      prog);
}

ParseStatus ParseOptions(int argc, char **argv, RunOptions *out) {
  static const option long_options[] = {
      {"dut", required_argument, nullptr, kOptDut},
      {"image", required_argument, nullptr, kOptImage},
      {"ref", required_argument, nullptr, kOptRef},
      {"log-dir", required_argument, nullptr, kOptLogDir},
      {"sdb", optional_argument, nullptr, kOptSdb},
      {"mtrace", optional_argument, nullptr, kOptMTrace},
      {"insttrace", optional_argument, nullptr, kOptInstTrace},
      {"trace-reg", required_argument, nullptr, kOptTraceReg},
      {"trace-mem", required_argument, nullptr, kOptTraceMem},
      {"help", no_argument, nullptr, 'h'},
      {nullptr, 0, nullptr, 0},
  };

  optind = 1;
  while (true) {
    const int opt = getopt_long(argc, argv, "h", long_options, nullptr);
    if (opt == -1) break;

    switch (opt) {
      case kOptDut:
        out->dut_path = optarg;
        break;
      case kOptImage:
        out->image_path = optarg;
        break;
      case kOptRef:
        if (optarg[0] == '\0') {
          std::fprintf(stderr, "--ref path cannot be empty\n");
          return ParseStatus::kError;
        }
        out->ref_path = optarg;
        break;
      case kOptSdb:
        if (!ParseSwitch(optarg, &out->enable_sdb)) {
          std::fprintf(stderr, "invalid --sdb value: %s\n", optarg);
          return ParseStatus::kError;
        }
        break;
      case kOptLogDir:
        out->log_dir = optarg;
        break;
      case kOptMTrace:
        if (!ParseSwitch(optarg, &out->enable_mtrace)) {
          std::fprintf(stderr, "invalid --mtrace value: %s\n", optarg);
          return ParseStatus::kError;
        }
        break;
      case kOptInstTrace:
        if (!ParseSwitch(optarg, &out->enable_insttrace)) {
          std::fprintf(stderr, "invalid --insttrace value: %s\n", optarg);
          return ParseStatus::kError;
        }
        break;
      case kOptTraceReg: {
        TraceRegisterTarget register_target;
        if (!ParseRegisterTarget(optarg, &register_target)) {
          std::fprintf(stderr, "invalid --trace-reg target: %s\n", optarg);
          return ParseStatus::kError;
        }
        out->trace_regs.push_back(register_target);
        break;
      }
      case kOptTraceMem: {
        TraceMemoryTarget target;
        if (!ParseMemTarget(optarg, &target)) {
          std::fprintf(stderr, "invalid --trace-mem target: %s\n", optarg);
          return ParseStatus::kError;
        }
        out->trace_mems.push_back(target);
        break;
      }
      case 'h':
        return ParseStatus::kHelp;
      default:
        return ParseStatus::kError;
    }
  }

  if (optind < argc) {
    std::fprintf(stderr, "unexpected positional argument: %s\n", argv[optind]);
    return ParseStatus::kError;
  }
  if (out->dut_path.empty()) {
    std::fprintf(stderr, "missing required option --dut\n");
    return ParseStatus::kError;
  }
  if (out->image_path.empty()) {
    std::fprintf(stderr, "missing required option --image\n");
    return ParseStatus::kError;
  }
  if (out->log_dir.empty()) {
    std::fprintf(stderr, "--log-dir cannot be empty\n");
    return ParseStatus::kError;
  }
  return ParseStatus::kOk;
}
