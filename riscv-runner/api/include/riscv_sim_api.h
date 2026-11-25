#ifndef RISCV_SIM_API_H
#define RISCV_SIM_API_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// runner 与动态模型共享的 C ABI。公开签名或结构布局变更时递增版本号。
#define RV_SIM_ABI_VERSION 15u

// 模型内部状态由动态库持有，runner 通过不透明句柄访问。
typedef struct rv_sim_model rv_sim_model_t;

// 模型可以通过 supported_roles 同时声明两种角色。
#define RV_SIM_SUPPORT_DUT 1u
#define RV_SIM_SUPPORT_REF 2u

// 模型实例在本次运行中的角色。
typedef enum {
  RV_SIM_ROLE_DUT = 0, // 被测模型
  RV_SIM_ROLE_REF = 1  // 参考模型
} rv_sim_role_t;

// 实例配置。模型需要跨调用使用输出路径时，应在 rv_sim_create() 中复制字符串。
typedef struct {
  rv_sim_role_t role;             // DUT 日志上屏，REF 日志不上屏
  const char *output_path_prefix; // 实例输出路径前缀
} rv_sim_runtime_config_t;

// 调试接口可读取的寄存器类别。
typedef enum {
  RV_SIM_REG_PC, // 当前 PC，忽略 index
  RV_SIM_REG_GPR // 通用寄存器，index < model_info.gpr_count
} rv_sim_reg_kind_t;

// 单条退休指令的内存访问类型。
typedef enum {
  RV_SIM_MEM_NONE = 0, // 无访问
  RV_SIM_MEM_READ = 1, // 读
  RV_SIM_MEM_WRITE = 2 // 写
} rv_sim_mem_op_t;

// 指令退休后的 M 模式 CSR 快照。
typedef struct {
  uint32_t mstatus;
  uint32_t mtvec;
  uint32_t mepc;
  uint32_t mcause;
  uint32_t mtval;
} rv_sim_csr_state_t;

// 单条指令的退休记录，描述其架构行为，供校验、差分、状态同步和轨迹输出使用。
// GPR 写回、访存和重定向字段分别由 gpr_we、mem_op 和 redirect_valid
// 标记是否有效。
typedef struct {
  uint32_t pc;    // 指令 PC
  uint32_t instr; // 指令内容
  uint64_t instid; // 模型分配的指令标识，可用于诊断和轨迹关联
  uint8_t gpr_we;         // GPR 写回标志，取值为 0 或 1
  uint8_t gpr_waddr;      // GPR 索引，小于模型的 gpr_count
  uint32_t gpr_wdata;     // GPR 写数据
  rv_sim_mem_op_t mem_op; // 内存访问类型
  uint32_t mem_addr;      // 内存地址
  uint32_t mem_data;      // 低 mem_size 字节有效
  uint8_t mem_size; // 访问字节数，RV32 模型有访存时取 1、2 或 4
  uint8_t
      redirect_valid; // 重定向标志，取值为 0 或 1。FENCE.I 串行化的目标为 pc+4
  uint32_t redirect_target_pc; // 重定向目标 PC
  rv_sim_csr_state_t csr;      // 指令执行后的 CSR
  uint8_t skip_difftest; // 设为 1 时用 DUT 的退休记录同步参考模型
} rv_sim_retire_trace_t;

// runner 在实例化前查询平台信息。差分运行使用同一 ISA 和平台的 DUT、REF。
typedef struct {
  uint32_t abi_version;     // 必须为 RV_SIM_ABI_VERSION
  uint64_t platform_id;     // DUT / REF 的内存与 MMIO 布局必须一致
  uint32_t xlen;            // 整数寄存器位宽，runner 支持 32
  uint32_t gpr_count;       // 通用寄存器数量，runner 支持 16 或 32
  uint32_t supported_roles; // RV_SIM_SUPPORT_* 位集合
} rv_sim_model_info_t;

// 创建模型实例，成功时将句柄写入 out。同一实例的操作由调用方串行执行。
int rv_sim_create(const rv_sim_runtime_config_t *config, rv_sim_model_t **out);

// 将裸镜像复制到模型约定的加载地址。镜像须完整落在加载窗口内。
int rv_sim_load_image(rv_sim_model_t *model, const void *image, size_t size);

// 复位模型。runner 在加载镜像后调用。
int rv_sim_reset(rv_sim_model_t *model);

// 推进一条退休指令。返回 0 时 out 有效，ECANCELED
// 表示模型请求退出，其余值表示错误。
int rv_sim_execute_instruction(rv_sim_model_t *model,
                               rv_sim_retire_trace_t *out);

// 将退休记录中的 GPR、CSR、下一 PC 和有效的内存写入同步给参考模型。
// instid 由各模型独立维护，MMIO 副作用由 DUT 执行。
int rv_sim_execute_behavior(rv_sim_model_t *model,
                            const rv_sim_retire_trace_t *trace);

// 可选调试接口。读取当前 PC 或指定 GPR，成功时将寄存器值写入 out。
int rv_sim_read_register(rv_sim_model_t *model, rv_sim_reg_kind_t kind,
                         uint32_t index, uint64_t *out);

// 可选调试接口。成功时将 addr 起始的 size 个原始字节写入 buf。
int rv_sim_read_memory(rv_sim_model_t *model, uint64_t addr, void *buf,
                       size_t size);

// 销毁模型实例。runner 在卸载动态库前调用。
void rv_sim_destroy(rv_sim_model_t *model);

// 查询动态库的 ABI、ISA、平台标识和角色能力。查询独立于实例生命周期。
int rv_sim_query_model(rv_sim_model_info_t *out);

#ifdef __cplusplus
}
#endif

#endif
