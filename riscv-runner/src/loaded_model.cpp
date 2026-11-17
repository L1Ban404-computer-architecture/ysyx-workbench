#include "loaded_model.h"

#include <dlfcn.h>

#include <cerrno>
#include <cinttypes>

#include "logger.h"

namespace {

// 打印参与握手的平台契约，便于定位 ABI 或平台哈希不一致的模型。
void DumpModelInfo(const char *label, const rv_sim_model_info_t &p) {
  RunnerLog(true, "  %s: abi=%u xlen=%u gprs=%u platform_id=0x%016" PRIx64 " roles=0x%x\n",
            label, p.abi_version, p.xlen, p.gpr_count, p.platform_id, p.supported_roles);
}

struct HandshakeResult {
  rv_sim_model_info_t info = {};
  bool queried = false;
  bool compatible = false;
};

// 校验单个模型的 ABI、ISA 和请求角色。
HandshakeResult CheckOneModel(const char *label, LoadedModel &model) {
  HandshakeResult result;
  if (model.QueryModel(&result.info) != 0) {
    RunnerLog(true, "%s: rv_sim_query_model failed\n", model.path().c_str());
    return result;
  }
  result.queried = true;

  bool ok = true;
  if (result.info.abi_version != RV_SIM_ABI_VERSION) {
    RunnerLog(true, "handshake: %s abi_version=%u, runner expects %u\n",
              model.path().c_str(), result.info.abi_version,
              RV_SIM_ABI_VERSION);
    ok = false;
  }
  if (result.info.xlen != 32 ||
      (result.info.gpr_count != 16 && result.info.gpr_count != 32)) {
    RunnerLog(true, "handshake: unsupported XLEN/GPR count\n");
    ok = false;
  }
  const uint32_t role = std::string(label) == "dut" ? RV_SIM_SUPPORT_DUT : RV_SIM_SUPPORT_REF;
  if ((result.info.supported_roles & role) == 0) {
    RunnerLog(true, "handshake: %s does not support role %s\n", model.path().c_str(), label);
    ok = false;
  }

  if (!ok) DumpModelInfo(label, result.info);
  result.compatible = ok;
  return result;
}

}  // namespace

bool CheckHandshake(LoadedModel &dut, LoadedModel *ref) {
  const HandshakeResult dut_result = CheckOneModel("dut", dut);
  bool ok = dut_result.compatible;

  if (ref != nullptr) {
    const HandshakeResult ref_result = CheckOneModel("ref", *ref);
    ok = ref_result.compatible && ok;
    // DUT 与 reference 必须服务于同一平台，否则退休轨迹没有比较意义。
    if (dut_result.queried && ref_result.queried &&
        (dut_result.info.platform_id != ref_result.info.platform_id ||
         dut_result.info.xlen != ref_result.info.xlen ||
         dut_result.info.gpr_count != ref_result.info.gpr_count)) {
      RunnerLog(true, "handshake: DUT and reference ISA/platform differ\n");
      DumpModelInfo("dut", dut_result.info);
      DumpModelInfo("ref", ref_result.info);
      ok = false;
    }
  }

  if (!ok) RunnerLog(true, "platform contract mismatch\n");
  return ok;
}

LoadedModel::~LoadedModel() { Close(); }

bool LoadedModel::Open(const char *path) {
  Close();
  path_ = path;
  handle_ = dlopen(path, RTLD_NOW | RTLD_LOCAL);
  if (handle_ == nullptr) {
    RunnerLog(true, "cannot load %s: %s\n", path, dlerror());
    return false;
  }

  // 握手符号必须最先解析。已知不兼容的旧 ABI 往往缺少新入口，
  // 应该给出 ABI/platform 诊断，而不是被后续的缺失符号掩盖。
  api_.query_model =
      reinterpret_cast<QueryModelFn>(ResolveRaw("rv_sim_query_model"));
  if (api_.query_model == nullptr) {
    Close();
    return false;
  }
  rv_sim_model_info_t platform = {};
  if (api_.query_model(&platform) != 0 ||
      platform.abi_version != RV_SIM_ABI_VERSION) {
    RunnerLog(true, "incompatible model ABI in %s: expected %u\n", path, RV_SIM_ABI_VERSION);
    Close();
    return false;
  }

  info_ = platform;

  // ABI 兼容后再解析其余入口。
  api_.create = reinterpret_cast<CreateFn>(ResolveRaw("rv_sim_create"));
  api_.load_image =
      reinterpret_cast<LoadImageFn>(ResolveRaw("rv_sim_load_image"));
  api_.reset = reinterpret_cast<ResetFn>(ResolveRaw("rv_sim_reset"));
  api_.execute_instruction = reinterpret_cast<ExecuteInstructionFn>(
      ResolveRaw("rv_sim_execute_instruction"));
  api_.execute_behavior =
      reinterpret_cast<ExecuteBehaviorFn>(ResolveRaw("rv_sim_execute_behavior"));
  api_.read_register = reinterpret_cast<ReadRegisterFn>(
      ResolveOptionalRaw("rv_sim_read_register"));
  api_.read_memory =
      reinterpret_cast<ReadMemoryFn>(ResolveOptionalRaw("rv_sim_read_memory"));
  api_.destroy = reinterpret_cast<DestroyFn>(ResolveRaw("rv_sim_destroy"));
  if (api_.create == nullptr || api_.load_image == nullptr ||
      api_.reset == nullptr ||
      api_.execute_instruction == nullptr || api_.execute_behavior == nullptr ||
      api_.destroy == nullptr || api_.query_model == nullptr) {
    Close();
    return false;
  }
  return true;
}

bool LoadedModel::Instantiate(const rv_sim_runtime_config_t &config,
                              const std::vector<uint8_t> &image) {
  if (model_ != nullptr) {
    RunnerLog(true, "%s: model is already instantiated\n", path_.c_str());
    return false;
  }
  int rc = api_.create(&config, &model_);
  if (rc != 0 || model_ == nullptr) {
    RunnerLog(true, "%s: rv_sim_create failed: rc=%d\n", path_.c_str(), rc);
    DestroyInstance();
    return false;
  }
  rc = api_.load_image(model_, image.data(), image.size());
  if (rc != 0) {
    RunnerLog(true, "%s: rv_sim_load_image failed: rc=%d\n", path_.c_str(),
              rc);
    DestroyInstance();
    return false;
  }
  rc = api_.reset(model_);
  if (rc != 0) {
    RunnerLog(true, "%s: rv_sim_reset failed: rc=%d\n", path_.c_str(), rc);
    DestroyInstance();
    return false;
  }
  return true;
}

int LoadedModel::ExecuteInstruction(rv_sim_retire_trace_t *out) {
  return api_.execute_instruction(model_, out);
}

int LoadedModel::ExecuteBehavior(const rv_sim_retire_trace_t *trace) {
  return api_.execute_behavior(model_, trace);
}

int LoadedModel::ReadRegister(rv_sim_reg_kind_t kind, uint32_t index,
                              uint64_t *out) {
  if (api_.read_register == nullptr) return ENOSYS;
  return api_.read_register(model_, kind, index, out);
}

int LoadedModel::ReadMemory(uint64_t addr, void *buf, size_t size) {
  if (api_.read_memory == nullptr) return ENOSYS;
  return api_.read_memory(model_, addr, buf, size);
}

int LoadedModel::QueryModel(rv_sim_model_info_t *out) {
  *out = info_;
  return 0;
}

const std::string &LoadedModel::path() const { return path_; }

void *LoadedModel::ResolveRaw(const char *symbol) {
  dlerror();
  void *raw = dlsym(handle_, symbol);
  if (const char *error = dlerror(); error != nullptr) {
    RunnerLog(true, "%s: missing %s (%s)\n", path_.c_str(), symbol, error);
    return nullptr;
  }
  return raw;
}

void *LoadedModel::ResolveOptionalRaw(const char *symbol) {
  dlerror();
  void *raw = dlsym(handle_, symbol);
  return dlerror() == nullptr ? raw : nullptr;
}

void LoadedModel::DestroyInstance() {
  if (model_ != nullptr && api_.destroy != nullptr) {
    api_.destroy(model_);
    model_ = nullptr;
  }
}

void LoadedModel::Close() {
  // 模型实例依赖动态库中的 destroy 符号，必须先销毁实例再关闭 so。
  DestroyInstance();
  if (handle_ != nullptr) {
    dlclose(handle_);
    handle_ = nullptr;
  }
  api_ = {};
  info_ = {};
}
