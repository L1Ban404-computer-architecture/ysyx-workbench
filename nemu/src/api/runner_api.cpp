#include "core/model.hpp"

#include <cstdlib>
#include <new>

// C ABI 句柄独占一个模型实例。
struct rv_sim_model {
  nemu::Model model;
};

#define RV_SIM_EXPORT __attribute__((visibility("default")))

extern "C" {

RV_SIM_EXPORT rv_sim_model_t *rv_sim_create_with_image(
    const rv_sim_runtime_config_t *config, const void *image, size_t size) {
  auto *model = new (std::nothrow) rv_sim_model();
  if (model == nullptr || model->model.initialize(*config) != 0 ||
      model->model.loadImage(image, size) != 0) {
    delete model;
    std::abort();
  }
  model->model.reset();
  return model;
}

RV_SIM_EXPORT int rv_sim_execute_instruction(
    rv_sim_model_t *model, rv_sim_retire_trace_t *out_retire) {
  return model->model.execute(out_retire);
}

RV_SIM_EXPORT int rv_sim_execute_behavior(
    rv_sim_model_t *model, const rv_sim_retire_trace_t *retire) {
  return model->model.apply(*retire);
}

RV_SIM_EXPORT int rv_sim_read_register(rv_sim_model_t *model,
                                       rv_sim_reg_kind_t kind, uint32_t index,
                                       uint64_t *out) {
  return model->model.readRegister(kind, index, out);
}

RV_SIM_EXPORT int rv_sim_read_memory(rv_sim_model_t *model, uint64_t address,
                                     void *buffer, size_t size) {
  return model->model.readMemory(address, buffer, size);
}

RV_SIM_EXPORT void rv_sim_destroy(rv_sim_model_t *model) {
  delete model;
}

} // extern "C"
