#include "model.h"

#include <dlfcn.h>

#include <cerrno>
#include <type_traits>

LoadedModel::LoadedModel(const std::string &path, rv_sim_role_t role,
                         const std::string &output_path_prefix,
                         const std::vector<uint8_t> &image)
    : path_(path), handle_(dlopen(path_.c_str(), RTLD_NOW | RTLD_LOCAL)) {
  const auto bind = [this](auto &entry, const char *symbol) {
    using Entry = std::remove_reference_t<decltype(entry)>;
    entry = reinterpret_cast<Entry>(dlsym(handle_, symbol));
  };

  bind(api_.create_with_image, "rv_sim_create_with_image");
  bind(api_.execute_instruction, "rv_sim_execute_instruction");
  bind(api_.execute_behavior, "rv_sim_execute_behavior");
  bind(api_.read_register, "rv_sim_read_register");
  bind(api_.read_memory, "rv_sim_read_memory");
  bind(api_.destroy, "rv_sim_destroy");

  const rv_sim_runtime_config_t config{role, output_path_prefix.c_str()};
  model_ = api_.create_with_image(&config, image.data(), image.size());
}

LoadedModel::~LoadedModel() {
  api_.destroy(model_);
  dlclose(handle_);
}

int LoadedModel::ExecuteInstruction(rv_sim_retire_trace_t *out_retire) {
  return api_.execute_instruction(model_, out_retire);
}

int LoadedModel::ExecuteBehavior(const rv_sim_retire_trace_t *retire) {
  return api_.execute_behavior(model_, retire);
}

int LoadedModel::ReadRegister(rv_sim_reg_kind_t kind, uint32_t index,
                              uint64_t *out) {
  return api_.read_register(model_, kind, index, out);
}

int LoadedModel::ReadMemory(uint64_t addr, void *buf, size_t size) {
  if (api_.read_memory == nullptr)
    return ENOSYS;
  return api_.read_memory(model_, addr, buf, size);
}

const std::string &LoadedModel::path() const { return path_; }
