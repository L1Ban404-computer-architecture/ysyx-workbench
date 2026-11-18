#ifndef RISCV_SIM_API_H
#define RISCV_SIM_API_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// C ABI 版本，公开签名或结构布局变更时递增
#define RV_SIM_ABI_VERSION 15u

typedef struct rv_sim_model rv_sim_model_t;

#define RV_SIM_SUPPORT_DUT 1u
#define RV_SIM_SUPPORT_REF 2u

// 模型运行期身份
typedef enum {
  RV_SIM_ROLE_DUT = 0, // 被测模型
  RV_SIM_ROLE_REF = 1  // 参考模型
} rv_sim_role_t;

// 运行期配置，字符串仅在 rv_sim_create() 期间有效
typedef struct {
  rv_sim_role_t role;             // DUT 日志上屏，REF 日志不上屏
  const char *output_path_prefix; // 实例输出路径前缀
} rv_sim_runtime_config_t;

// 可调试读取的寄存器类别
typedef enum {
  RV_SIM_REG_PC, // 当前 PC，忽略 index
  RV_SIM_REG_GPR // 通用寄存器，index < model_info.gpr_count
} rv_sim_reg_kind_t;

// 退休指令的内存访问类型
typedef enum {
  RV_SIM_MEM_NONE = 0, // 无访问
  RV_SIM_MEM_READ = 1, // 读
  RV_SIM_MEM_WRITE = 2 // 写
} rv_sim_mem_op_t;

// M-mode CSR 架构状态
typedef struct {
  uint32_t mstatus;
  uint32_t mtvec;
  uint32_t mepc;
  uint32_t mcause;
  uint32_t mtval;
} rv_sim_csr_state_t;

// 单条退休指令的架构行为，用于差分和状态同步
typedef struct {
  uint32_t pc;                 // 指令 PC
  uint32_t instr;              // 指令内容
  uint64_t instid;             // 指令编号
  uint8_t gpr_we;              // GPR 写使能
  uint8_t gpr_waddr;           // GPR 写地址
  uint32_t gpr_wdata;          // GPR 写数据
  rv_sim_mem_op_t mem_op;      // 内存访问类型
  uint32_t mem_addr;           // 内存地址
  uint32_t mem_data;           // 低 mem_size 字节有效
  uint8_t mem_size;            // 访问字节数
  uint8_t redirect_valid;      // 控制转移或 FENCE.I 串行化；后者目标为 pc+4
  uint32_t redirect_target_pc; // 重定向目标 PC
  rv_sim_csr_state_t csr;      // 指令执行后的 CSR
  uint8_t skip_difftest;       // 跳过本次差分执行
} rv_sim_retire_trace_t;

// 模型自描述信息；runner 不携带目标平台配置。
typedef struct {
  uint32_t abi_version; // 必须为 RV_SIM_ABI_VERSION
  uint64_t platform_id; // DUT / REF 的内存与 MMIO 布局必须一致
  uint32_t xlen;
  uint32_t gpr_count;
  uint32_t supported_roles; // RV_SIM_SUPPORT_* 位集合
} rv_sim_model_info_t;

// 创建模型，同一实例不可并发操作
int rv_sim_create(const rv_sim_runtime_config_t *config, rv_sim_model_t **out);

// 加载原始镜像，偏移 0 映射 模型声明的镜像加载地址
// 镜像须位于单个存储窗口且不超过 模型声明的镜像窗口，该调用不会复位模型
int rv_sim_load_image(rv_sim_model_t *model, const void *image, size_t size);

// 复位模型
int rv_sim_reset(rv_sim_model_t *model);

// 执行一条指令，0 表示成功，ECANCELED 表示请求退出，其他值表示错误
// 返回非零值时 out 无效
int rv_sim_execute_instruction(rv_sim_model_t *model,
                               rv_sim_retire_trace_t *out);

// 同步 trace 中的 GPR、CSR、下一 PC 和有效 Store
// 不回放 instid 和 MMIO 副作用
int rv_sim_execute_behavior(rv_sim_model_t *model,
                            const rv_sim_retire_trace_t *trace);

// 供 SDB 读取寄存器，可选接口
int rv_sim_read_register(rv_sim_model_t *model, rv_sim_reg_kind_t kind,
                         uint32_t index, uint64_t *out);

// 供 SDB 读取内存，可选接口
int rv_sim_read_memory(rv_sim_model_t *model, uint64_t addr, void *buf,
                       size_t size);

// 销毁模型并释放资源
void rv_sim_destroy(rv_sim_model_t *model);

// 查询模型 ISA、平台标识和角色能力，无需创建实例
int rv_sim_query_model(rv_sim_model_info_t *out);

#ifdef __cplusplus
}
#endif

#endif
