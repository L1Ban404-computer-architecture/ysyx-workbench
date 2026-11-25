#include "model.h"

#include <dlfcn.h>

#include <cerrno>
#include <type_traits>

LoadedModel::~LoadedModel() { Close(); }

void LoadedModel::Open(const char *path) {
  Close();
  path_ = path;
  handle_ = dlopen(path, RTLD_NOW | RTLD_LOCAL);

  const auto bind = [this](auto &entry, const char *symbol) {
    using Entry = std::remove_reference_t<decltype(entry)>;
    entry = reinterpret_cast<Entry>(dlsym(handle_, symbol));
  };

  decltype(&rv_sim_query_model) query_model = nullptr;
  bind(query_model, "rv_sim_query_model");
  query_model(&info_);

  bind(api_.create, "rv_sim_create");
  bind(api_.load_image, "rv_sim_load_image");
  bind(api_.reset, "rv_sim_reset");
  bind(api_.execute_instruction, "rv_sim_execute_instruction");
  bind(api_.execute_behavior, "rv_sim_execute_behavior");
  bind(api_.read_register, "rv_sim_read_register");
  bind(api_.read_memory, "rv_sim_read_memory");
  bind(api_.destroy, "rv_sim_destroy");
}

void LoadedModel::Instantiate(const rv_sim_runtime_config_t &config,
                              const std::vector<uint8_t> &image) {
  api_.create(&config, &model_);
  api_.load_image(model_, image.data(), image.size());
  api_.reset(model_);
}

int LoadedModel::ExecuteInstruction(rv_sim_retire_trace_t *out_retire) {
  return api_.execute_instruction(model_, out_retire);
}

int LoadedModel::ExecuteBehavior(const rv_sim_retire_trace_t *retire) {
  return api_.execute_behavior(model_, retire);
}

int LoadedModel::ReadRegister(rv_sim_reg_kind_t kind, uint32_t index,
                              uint64_t *out) {
  if (api_.read_register == nullptr)
    return ENOSYS;
  return api_.read_register(model_, kind, index, out);
}

int LoadedModel::ReadMemory(uint64_t addr, void *buf, size_t size) {
  if (api_.read_memory == nullptr)
    return ENOSYS;
  return api_.read_memory(model_, addr, buf, size);
}

const std::string &LoadedModel::path() const { return path_; }

void LoadedModel::Close() {
  // 先调用库内的 destroy，随后才能卸载其实现。
  if (model_ != nullptr) {
    api_.destroy(model_);
    model_ = nullptr;
  }
  if (handle_ != nullptr) {
    dlclose(handle_);
    handle_ = nullptr;
  }
  api_ = {};
  info_ = {};
}
