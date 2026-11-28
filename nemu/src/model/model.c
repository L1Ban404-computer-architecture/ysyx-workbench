#include "model.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "cpu/decode.h"
#include "device/device.h"
#include "isa.h"
#include "memory/paddr.h"
#include "memory/storage.h"
#include "platform/platform.h"
#include "utils/log.h"

// runner 持有不透明句柄，模型独立拥有执行和设备状态。
struct rv_sim_model {
  CPU_state cpu;
  AddressSpace space;
  Storage storage;
  Logger logger;
  Devices devices;
  uint64_t instid; // 单步执行和退休回放共用的序号
  bool quit_pending;
};

static int model_init(rv_sim_model_t *model,
                      const rv_sim_runtime_config_t *config, const void *image,
                      size_t size) {
  if (config->role != RV_SIM_ROLE_DUT && config->role != RV_SIM_ROLE_REF) {
    return EINVAL;
  }

  // 只有 DUT 启用设备功能和日志上屏。
  const bool dut = config->role == RV_SIM_ROLE_DUT;
  int rc = log_open(&model->logger, config->output_path_prefix, dut);
  if (rc != 0)
    return rc;

  // 先注册普通存储，让设备映射对完整地址图做重叠检查。
  rc = storage_init(&model->storage, &model->space);
  if (rc != 0)
    return rc;
  rc = init_device(&model->devices, &model->space, &model->logger,
                   dut ? DEVICE_FUNCTIONAL : DEVICE_REPLAY);
  if (rc != 0)
    return rc;
  rc = storage_load_initial_image(&model->space, image, size);
  if (rc != 0)
    return rc;
  isa_reset(&model->cpu, CONFIG_RESET_VECTOR);
  return 0;
}

rv_sim_model_t *model_create(const rv_sim_runtime_config_t *config,
                             const void *image, size_t size) {
  rv_sim_model_t *model = malloc(sizeof(*model));
  if (model == NULL)
    return NULL;
  *model = (rv_sim_model_t){0};
  if (model_init(model, config, image, size) != 0) {
    model_destroy(model);
    return NULL;
  }
  return model;
}

void model_destroy(rv_sim_model_t *model) {
  if (model == NULL)
    return;
  // 设备借用日志，先销毁设备再关闭日志。
  device_destroy(&model->devices);
  storage_destroy(&model->storage);
  log_close(&model->logger);
  free(model);
}

int model_exec_once(rv_sim_model_t *model, rv_sim_retire_trace_t *out) {
  if (out == NULL)
    return EINVAL;
  if (model->quit_pending) {
    *out = (rv_sim_retire_trace_t){0};
    return ECANCELED;
  }

  const vaddr_t pc = model->cpu.pc;
  Decode s = {.pc = pc, .snpc = pc + 4, .dnpc = pc + 4};
  isa_exec_once(&model->cpu, &model->space, &s);
  model->cpu.pc = s.dnpc;
  s.retire.instid = ++model->instid;
  *out = s.retire;
  // 当前退休记录先完整发布，关闭窗口在下一次入口返回 ECANCELED。
  model->quit_pending = device_update(&model->devices);
  return 0;
}

int model_apply_retire(rv_sim_model_t *model,
                       const rv_sim_retire_trace_t *retire) {
  // 先验证整条记录，避免非法写入留下部分回放状态。
  uint32_t mem_op;
  _Static_assert(sizeof(mem_op) == sizeof(retire->mem_op),
                 "runner ABI enum size");
  memcpy(&mem_op, &retire->mem_op, sizeof(mem_op));
  if (mem_op > RV_SIM_MEM_WRITE)
    return EINVAL;
  if (retire->gpr_we && retire->gpr_waddr >= CONFIG_GPR_COUNT)
    return EINVAL;

  if (mem_op == RV_SIM_MEM_READ && !paddr_valid_width(retire->mem_size)) {
    return EINVAL;
  }
  if (mem_op == RV_SIM_MEM_WRITE) {
    int rc = storage_replay_write(&model->space, retire->mem_addr,
                                  retire->mem_size, retire->mem_data);
    if (rc != 0)
      return rc;
  }

  // 所有可能失败的检查均已完成，可以提交 CPU 状态。
  CPU_state *cpu = &model->cpu;
  if (retire->gpr_we && retire->gpr_waddr != 0) {
    cpu->gpr[retire->gpr_waddr] = retire->gpr_wdata;
  }
  cpu->gpr[0] = 0;
  cpu->mstatus = retire->csr.mstatus;
  cpu->mtvec = retire->csr.mtvec;
  cpu->mepc = retire->csr.mepc;
  cpu->mcause = retire->csr.mcause;
  cpu->mtval = retire->csr.mtval;
  // 未发生重定向时，下一条指令位于当前记录的 PC 后 4 字节。
  cpu->pc =
      retire->redirect_valid ? retire->redirect_target_pc : retire->pc + 4;
  ++model->instid;
  return 0;
}

int model_read_register(const rv_sim_model_t *model, rv_sim_reg_kind_t kind,
                        uint32_t index, uint64_t *out) {
  if (out == NULL)
    return EINVAL;
  const CPU_state *cpu = &model->cpu;
  switch (kind) {
  case RV_SIM_REG_PC:
    *out = cpu->pc;
    return 0;
  case RV_SIM_REG_GPR:
    if (index >= CONFIG_GPR_COUNT)
      return EINVAL;
    *out = cpu->gpr[index];
    return 0;
  }
  return EINVAL;
}

int model_read_memory(const rv_sim_model_t *model, uint64_t address,
                      void *buffer, size_t size) {
  return storage_debug_read(&model->space, address, buffer, size);
}
