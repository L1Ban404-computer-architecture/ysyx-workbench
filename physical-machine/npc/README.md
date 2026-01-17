# NPC CPU 微架构报告

## 一、项目概述

本项目为 **RISC-V 32-bit CPU (NPC - YSYX 25080230)** 的硬件设计与实现。NPC 是一款基于五级流水线的 RISC-V 处理器，采用 Chisel HDL 高级硬件语言进行设计，通过 CIRCT 工具链生成 SystemVerilog RTL 代码，并使用 Verilator 进行仿真验证。

**核心配置指标：**
- **指令集架构**：RISC-V RV32I/RV32E
- **地址空间**：32位，内存大小 128MB（0x8000000）
- **内存基地址**：0x80000000
- **工作频率**：时钟周期 10ns（Verilator 仿真）
- **工作模式**：系统级模拟（CONFIG_MODE_SYSTEM）

---

## 二、整体架构

### 2.1 系统层次架构

```
┌─────────────────────────────────────────────────────────┐
│                    SoC 顶层 (ysyx_25080230)              │
├─────────────────────────────────────────────────────────┤
│                                                           │
│  ┌──────────────┐  ┌──────────┐  ┌─────────────────┐   │
│  │    CPU       │  │   CLINT  │  │  Bus Arbiter    │   │
│  │    Core      │  │  (中断    │  │  (总线仲裁)     │   │
│  │  (五级流水   │  │   控制)   │  │                 │   │
│  │   线)        │  └──────────┘  │  - Master I/D   │   │
│  └──────────────┘                │  - Slave I/O    │   │
│         │                        │  - Slave CLINT  │   │
│         ├──────────┬────────────┼─────────────────┘   │
│         │          │            │                      │
│    指令总线   数据总线      外部总线   (AXI4-Lite)     │
│    (IFU)      (LSU)        接口                        │
│         │          │            │                      │
└─────────┼──────────┼────────────┼──────────────────────┘
          │          │            │
     ┌────┴──────────┴────────┐   │
     │  片上存储系统(SimRAM)   │   │
     │  UART、RTC 等外设      │   │
     └────────────────────────┘   │
                                  │
     ┌─────────────────────────────┘
     │
  主存储接口
  (外部物理内存)
```

### 2.2 CPU 核心流水线设计

NPC 采用经典的**五级流水线**架构：

```
┌──────┐  ┌──────┐  ┌──────┐  ┌──────┐  ┌──────┐
│ IFU  │→ │ IDU  │→ │ EXU  │→ │ LSU  │→ │ WBU  │
│ 取指 │  │ 译码 │  │ 执行 │  │ 访存 │  │ 写回 │
└──────┘  └──────┘  └──────┘  └──────┘  └──────┘
   ↑                                         │
   └─────────────────────────────────────────┘
              PC 更新反馈路径
```

**各级详细功能说明：**

#### **第一级：IFU (Instruction Fetch Unit) - 取指单元**

```scala
// 核心职责：
- 从 PC 地址处取出下一条指令
- 通过 AXI4-Lite 总线与指令存储器通信
- 实现取指的握手协议 (valid/ready)
- 将 PC 和指令传递到下一级
```

**关键特性：**
- **状态机**：`addrWaitReady` → `backWaitValid`
  - `addrWaitReady`：等待 AXI 地址通道就绪
  - `backWaitValid`：等待数据返回
- **PC 初值**：0x80000000（从内存基地址开始）
- **PC 更新来源**：
  - PC+4（顺序执行）
  - PC+offset（跳转指令：分支/JAL）
  - ALU 结果（JALR 间接跳转）

**接口信号：**
```
输入：
  - pcRBus.valid：PC 有效信号
  - pcRBus.bits.pc：当前 PC 值
  - instMemBus.r_valid：指令返回有效
  - instMemBus.r_data：返回的指令数据

输出：
  - ifBus.valid：本级输出有效
  - ifBus.bits.pc：PC 值传递
  - ifBus.bits.inst：32 位指令
  - instMemBus.ar_valid：地址通道请求
  - instMemBus.ar_addr：请求的地址
```

---

#### **第二级：IDU (Instruction Decode Unit) - 指令译码单元**

```scala
// 核心职责：
- 对 32 位指令进行解码
- 生成控制信号
- 立即数扩展
- 读取通用寄存器操作数
- 读取 CSR（控制/状态寄存器）
```

**指令类型支持：**

NPC 支持 RV32I 主要指令类型：

| 指令格式 | 类型 | 示例 | 立即数生成 |
|---------|------|------|----------|
| R-type | 寄存器操作 | ADD, SUB, AND, OR, XOR, SLL, SRL, SRA | - |
| I-type | 立即数/加载 | ADDI, LW, JALR | 12bit符号扩展 |
| S-type | 存储 | SW, SH, SB | 12bit符号扩展 |
| B-type | 分支 | BEQ, BNE, BLT, BGE | 12bit，左移1bit |
| U-type | 高立即数 | LUI, AUIPC | 20bit << 12 |
| J-type | 无条件跳转 | JAL | 20bit，左移1bit |

**立即数生成逻辑：**

```scala
val immI = Cat(Fill(20, inst(31)), inst(31, 20))  // 12bit 符号扩展
val immS = Cat(Fill(20, inst(31)), inst(31, 25), inst(11, 7))
val immB = Cat(
  Fill(19, inst(31)),
  inst(31), inst(7),
  inst(30, 25), inst(11, 8), 0.U(1.W)
)  // 分支立即数，已左移 1bit
val immU = Cat(inst(31, 12), Fill(12, 0.U))  // 高 20 位
val immJ = Cat(
  Fill(11, inst(31)),
  inst(31), inst(19, 12),
  inst(20), inst(30, 21), 0.U(1.W)
)  // JAL 立即数，已左移 1bit
```

**控制信号生成表（部分）：**

```
指令        data1Con data2Con aluCon   memWen memRen regWen regCon
─────────────────────────────────────────────────────────────────
ADD         0        0        ADD      0      0      1      RC_ALU
ADDI        0        1        ADD      0      0      1      RC_ALU
LUI         1        1        -        0      0      1      RC_ALU (imm)
LW          0        1        ADD      0      1      1      RC_MEM
SW          0        1        ADD      1      0      0      -
BEQ         0        0        EQ       0      0      0      -
JAL         -        -        -        0      0      1      RC_PC4
```

**寄存器读取：**
- 读通用寄存器（GPR）：x1-x31（x0 恒为 0）
- 读控制/状态寄存器（CSR）：用于特权指令
- 32 个 32-bit 通用寄存器

**接口信号：**
```
输入：
  - ifBus：上级传来的 PC 和指令
  - gprRead：从 GPR 文件读取的操作数
  - csrRead：从 CSR 文件读取的 CSR 值

输出：
  - idBus.valid：译码完成
  - idBus.bits.conSignals：所有控制信号
  - idBus.bits.imm：生成的立即数
  - idBus.bits.rs1data, rs2data：操作数
  - idBus.bits.rd：目的寄存器
  - idBus.bits.csrAddr：CSR 地址
```

---

#### **第三级：EXU (Execute Unit) - 执行单元**

```scala
// 核心职责：
- 执行算术逻辑运算
- 计算分支/跳转目标地址
- 处理 CSR 写入数据
```

**ALU 操作支持（11 种）：**

| 操作码 | 功能 | 示例 |
|------|------|------|
| ALU_ADD  | 加法 | ADD, ADDI |
| ALU_SUB  | 减法 | SUB |
| ALU_AND  | 按位与 | AND, ANDI |
| ALU_OR   | 按位或 | OR, ORI |
| ALU_XOR  | 按位异或 | XOR, XORI |
| ALU_SLL  | 逻辑左移 | SLL, SLLI |
| ALU_SRL  | 逻辑右移 | SRL, SRLI |
| ALU_SRA  | 算术右移 | SRA, SRAI |
| ALU_SLT  | 有符号比较 | SLT, SLTI |
| ALU_SLTU | 无符号比较 | SLTU, SLTIU |
| ALU_EQ   | 相等比较 | (用于 BEQ) |

**操作数选择逻辑：**

```scala
// data1Con：第一操作数选择
val operand_a = Mux(data1Con, 0.U, rs1data)
  // 0：使用 rs1
  // 1：使用 0（用于 LUI, AUIPC）

// data2Con：第二操作数选择
val operand_b = Mux(data2Con, imm, rs2data)
  // 0：使用 rs2
  // 1：使用立即数（用于 I-type, S-type）
```

**PC 偏移计算：**
```scala
out.pcOffset := in.pc + in.imm  // PC + 立即数偏移
```

**接口信号：**
```
输入：
  - idBus：来自 IDU 的译码结果
  
输出：
  - exBus.valid：执行完成
  - exBus.bits.aluResult：ALU 计算结果
  - exBus.bits.pcOffset：PC + 偏移值
  - exBus.bits.rs2data：rs2 数据（用于存储指令）
  - exBus.bits.csrWdata：CSR 写入数据
  - (传递所有控制信号)
```

---

#### **第四级：LSU (Load/Store Unit) - 访存单元**

```scala
// 核心职责：
- 通过 AXI4-Lite 总线与数据存储器通信
- 处理加载指令 (LW, LH, LB)
- 处理存储指令 (SW, SH, SB)
- 字节选择和符号扩展
- 数据地址计算
```

**状态机（3 个状态）：**

```
    ┌──────────────┐
    │ addrWaitReady│ (初始状态)
    └──────┬───────┘
           │ 内存操作请求
           ↓
    ┌──────────────┐
    │ backWaitValid│ (仅读操作)
    └──────┬───────┘
           │ 读响应返回 / 写响应返回
           ↓
    ┌──────────────┐       写数据等待
    │ dataWaitReady│◄─────(写操作特有)
    └──────────────┘
           │ 写完成
           ↓
       addrWaitReady
```

**访存操作类型：**

| 操作 | memRen | memWen | byteCon | 功能 |
|-----|--------|--------|---------|------|
| LW  | 1      | 0      | 0b10    | 加载 32 位字 |
| LH  | 1      | 0      | 0b01    | 加载 16 位字 |
| LB  | 1      | 0      | 0b00    | 加载 8 位字 |
| SW  | 0      | 1      | 0b1111  | 存储 32 位字 |
| SH  | 0      | 1      | 0b0011  | 存储 16 位字 |
| SB  | 0      | 1      | 0b0001  | 存储 8 位字 |

**字节选择逻辑：**
```
byteCon 编码：
  0b00 (BY_B)  → strb = 0b0001 (字节)
  0b01 (BY_H)  → strb = 0b0011 (半字)
  0b10 (BY_W)  → strb = 0b1111 (字)
```

**AXI4-Lite 接口映射：**

```
读操作流程：
IFU/LSU → ar_valid, ar_addr → Memory
         ← r_valid, r_data ← Memory
LSU → r_ready ↔ Memory

写操作流程：
LSU → aw_valid, aw_addr → Memory
    → w_valid, w_data, w_strb → Memory
    ← b_valid ← Memory
LSU → b_ready ↔ Memory
```

**接口信号：**
```
输入：
  - exBus：来自 EXU 的执行结果
  - dataMemBus：数据存储器 AXI4-Lite 接口
  
输出：
  - lsBus：传递加载的数据和各项结果
  - dataMemBus：驱动 AXI4-Lite 读写信号
```

---

#### **第五级：WBU (Write Back Unit) - 写回单元**

```scala
// 核心职责：
- 计算下一 PC 值 (DNPC)
- 确定 GPR 写入数据源
- 处理 CSR 写入
- 更新 PC 文件和通用寄存器
```

**下一 PC (DNPC) 计算逻辑：**

```scala
val pcPlus4 = in.pc + 4.U        // 顺序执行
val pcAlu = in.aluResult & ~1.U  // JALR 结果（清除最低位）
val pcBranch = Mux(
  in.aluResult(0) ^ in.conSignals.branchNot,
  in.pcOffset,     // 跳转
  pcPlus4          // 不跳转
)

val nextPc = MuxLookup(in.conSignals.pcCon, pcPlus4)(
  Seq(
    PC_PLUS4.U -> pcPlus4,      // 顺序执行 (BEQ/BNE 不跳转)
    PC_OFFSET_B.U -> pcBranch,  // 分支 (条件跳转)
    PC_OFFSET_J.U -> in.pcOffset,// JAL (无条件跳转)
    PC_ALU.U -> pcAlu           // JALR (间接跳转)
  )
)

// 异常处理
final_pc = Mux(
  in.conSignals.ecall,
  io.mtvecCSR,      // ecall 跳转到异常向量
  Mux(
    in.conSignals.mret,
    io.mepcCSR,     // mret 返回到异常前 PC
    nextPc
  )
)
```

**通用寄存器写入数据源选择：**

| regCon | 数据源 | 用途 | 示例 |
|--------|--------|------|------|
| RC_ALU  | ALU 结果 | 大多数运算指令 | ADD, ADDI, AND, XOR |
| RC_MEM  | 内存读数据 | 加载指令 | LW, LH, LB |
| RC_PC4  | PC+4 | 链接指令 | JAL, JALR |
| RC_AUIPC| AUIPC 结果 | AUIPC 指令 | AUIPC |
| RC_CSR  | CSR 读值 | CSR 读指令 | CSRR 系列 |

**特殊控制信号：**
- `regWen`：寄存器写使能
- `csrWen`：CSR 写使能
- `ecall`：环境调用（陷入异常）
- `mret`：从异常返回

**接口信号：**
```
输入：
  - lsBus：来自 LSU 的加载数据和结果
  - mtvecCSR, mepcCSR：来自 CSR 的异常处理地址
  
输出：
  - pcWBus：新的 PC 值
  - gprWbus：GPR 写入信号
  - csrWbus：CSR 写入信号
```

---

### 2.3 存储器/寄存器子系统

#### **PC 文件 (PC Register File)**
```scala
class PcFile extends Module {
  val pcReg = RegInit("h80000000".U(32.W))  // PC 初值：0x80000000
  
  // 状态管理：防止重复读写
  val pcBusIdle :: pcBusWaitReady :: Nil = Enum(2)
  
  // 读/写握手协议
  io.pcRBus.valid := (pcState === pcBusWaitReady)
  io.pcWBus.ready := (pcState === pcBusIdle) || io.pcRBus.fire
}
```

#### **通用寄存器文件 (GPRs File)**
```scala
class GPRsFile extends Module {
  val regs = Mem(32, UInt(32.W))
  
  // x0 特殊处理（恒为 0）
  when(io.waddr =/= 0.U) {
    regs(io.waddr) := io.wdata
  }
  
  // 同步到 C++ 仿真环境（DPI-C）
  val gprUpdateBox = Module(new GprUpdateBox)
  gprUpdateBox.io.regs := regs
}
```

#### **控制/状态寄存器 (CSR File)**

关键 CSR 寄存器：

| CSR 地址 | 名称 | 用途 |
|---------|------|------|
| 0x300   | mstatus | 机器模式状态 |
| 0x304   | mie | 机器中断使能 |
| 0x305   | mtvec | 异常/中断向量基址 |
| 0x340   | mscratch | 临时寄存器 |
| 0x341   | mepc | 异常 PC |
| 0x342   | mcause | 异常原因 |
| 0x343   | mtval | 异常值 |

---

### 2.4 流水线协调机制

#### **握手协议 (Handshake Protocol)**

采用 Decoupled 接口实现握手：
```scala
class Decoupled[T] extends Bundle {
  val valid = Output(Bool())   // 发送方：数据有效
  val ready = Input(Bool())    // 接收方：可接收
  val bits = Output(T)         // 数据
}
```

握手条件：`fire = valid & ready`

#### **流水线暂停机制**

通过 `ready` 信号实现暂停：
- 当下级 `ready = 0` 时，当前级暂停不向下输出
- 当前级的 `ready` 可能依赖下级的 `ready`

#### **流水线冲刷**

当发生分支/跳转时：
1. WBU 计算出新 PC
2. 新 PC 发送给 IFU
3. IFU 使用新地址取指
4. 中间的旧指令逐级流出（不产生副作用）

---

### 2.5 数据通路细节

#### **PC 更新路径**
```
WBU (计算 DNPC) → pcWBus → PcFile → pcRBus → IFU
```

#### **GPR 更新路径**
```
WBU (确定写数据) → gprWbus → GPRs File
  ↓ (读取)
IDU (读 rs1, rs2) ← gprReadBus ← GPRs File
```

#### **CSR 操作路径**
```
读：IDU/EXU → csrRead → CSRs File → IDU
写：WBU → csrWbus → CSRs File
```

---

## 三、指令集支持

### 3.1 支持的指令列表

**算术/逻辑运算（R-type 和 I-type）：**
```
ADD, SUB          (加/减)
AND, ANDI         (按位与)
OR, ORI           (按位或)
XOR, XORI         (按位异或)
SLL, SLLI         (逻辑左移)
SRL, SRLI         (逻辑右移)
SRA, SRAI         (算术右移)
SLT, SLTI         (有符号比较)
SLTU, SLTIU       (无符号比较)
```

**立即数加载：**
```
LUI               (加载高立即数)
AUIPC             (加 PC 的立即数)
```

**内存访问：**
```
LW, LH, LB        (加载 32/16/8 位)
LHU, LBU          (无符号加载)
SW, SH, SB        (存储 32/16/8 位)
```

**控制流：**
```
BEQ, BNE          (相等/不相等分支)
BLT, BGE          (有符号小于/大于等于分支)
BLTU, BGEU        (无符号分支)
JAL               (无条件跳转，保存返回地址)
JALR              (间接跳转，保存返回地址)
```

**特殊指令：**
```
ECALL             (环境调用，陷入异常)
EBREAK            (断点异常)
MRET              (从异常返回)
CSRRW             (CSR 读/写)
CSRRS, CSRRC      (CSR 置位/清位)
CSRRWI, etc       (立即数版本)
```

### 3.2 指令编码格式

所有指令均为 32-bit 固定宽度：

```
R-type:  [funct7(7)] [rs2(5)] [rs1(5)] [funct3(3)] [rd(5)] [opcode(7)]
I-type:  [imm(12)]   [rs1(5)] [funct3(3)] [rd(5)] [opcode(7)]
S-type:  [imm[11:5](7)] [rs2(5)] [rs1(5)] [funct3(3)] [imm[4:0](5)] [opcode(7)]
B-type:  [imm[12],...] [rs2(5)] [rs1(5)] [funct3(3)] [imm[4:1],...] [opcode(7)]
U-type:  [imm[31:12](20)] [rd(5)] [opcode(7)]
J-type:  [imm[20],...] [rd(5)] [opcode(7)]
```

---

## 四、特殊功能模块

### 4.1 中断/异常处理 (CLINT - Core Local Interrupt)

```
CLINT 功能：
  - 处理中断向量表（mtvec 指向的异常处理代码）
  - 支持 ecall 异常陷入
  - 支持 mret 从异常返回
  - 维护异常相关的 CSR（mepc, mcause, mtval）
```

### 4.2 总线仲裁器 (Bus Arbiter)

```
仲裁两个主设备的内存请求：
  1. IFU 的指令读取 (只读)
  2. LSU 的数据读写 (读/写)

从两个从设备：
  1. 片上 RAM (SimRAM)
  2. CLINT
```

### 4.3 外部接口 (AXI4-Lite)

标准 AXI4-Lite 总线协议：
```
读操作：
  - AR 通道（Address Read）：地址信息
  - R 通道（Read Response）：读取的数据

写操作：
  - AW 通道（Address Write）：地址信息
  - W 通道（Write Data）：数据和字节使能
  - B 通道（Write Response）：写入应答
```

---

## 五、仿真与验证

### 5.1 仿真框架

```
Chisel RTL (Scala)
       ↓ (CIRCT 编译)
SystemVerilog RTL (.sv)
       ↓ (Verilator 编译)
C++ 可执行仿真器
       ↓ (运行)
VCD/FST 波形文件
```

### 5.2 DPI-C 接口

通过 DPI-C (Direct Programming Interface for C/C++) 实现 C++ 与 Verilog 的交互：

```c
// GPR 更新同步
extern "C" void cpu_gpr_update(const svOpenArrayHandle regs_array);

// PC 更新同步
extern "C" void cpu_pc_update(int pc);

// 指令执行完成标记
extern "C" void cpu_exec_cycle();
```

### 5.3 配置选项

启用的调试追踪功能（来自 auto.conf）：
- **ITRACE**：指令执行追踪
- **MTRACE**：内存访问追踪
- **ETRACE**：异常追踪
- **FTRACE**：函数调用追踪
- **DTRACE**：差异测试追踪（与参考模型对比）

---

## 六、性能特点

### 6.1 优势
1. **五级流水线设计**
   - 理论峰值：每个时钟周期 1 个指令（IPC=1）
   - 简单指令可在一个周期内完成（实际上流水线内流动）

2. **AXI4-Lite 接口**
   - 标准化的内存接口
   - 支持多个主设备仲裁

3. **完善的特权指令支持**
   - ecall/mret 异常处理
   - CSR 读写
   - 支持中断

4. **调试与追踪功能完整**
   - 波形导出（FST 格式）
   - 多种执行追踪

### 6.2 限制
1. **单发射**
   - 一次只能发射一条指令，不支持超标量

2. **无分支预测**
   - 分支产生气泡（流水线停顿）

3. **无缓存**
   - 直接访问内存，无 Cache 优化

4. **同步设计**
   - 所有数据通路受单一时钟驱动

---

## 七、关键设计决策

### 7.1 流水线深度：5 级

| 权衡 | 说明 |
|------|------|
| **优点** | 时钟周期短，频率高；指令延迟相对较低（5 个周期） |
| **缺点** | 分支冲刷损失大；逻辑复杂度中等 |

### 7.2 寄存器位宽：32 位

- RISC-V RV32I/RV32E 标准
- 数据宽度：32 位
- 地址宽度：32 位
- 指令宽度：32 位

### 7.3 内存组织

```
地址空间 0x00000000 - 0x7FFFFFFF：一般可用
       0x80000000 - 0xFFFFFFFF：系统区（内存基址）
内存大小：128 MB (0x8000000)
```

### 7.4 访存策略

- **指令访存**：IFU 通过独立的 AXI4-Lite 总线
- **数据访存**：LSU 通过独立的 AXI4-Lite 总线
- **总线仲裁**：Bus Arbiter 仲裁对同一片内存的访问

---

## 八、工作流程示例

### 8.1 简单 ADD 指令执行

```
周期 1 (IF):   PC=0x80000000 → 取出 ADD 指令
                               ↓
周期 2 (ID):   译码 ADD 指令，读取 rs1, rs2 寄存器
               conSignals.aluCon = ALU_ADD
               conSignals.regCon = RC_ALU
                               ↓
周期 3 (EX):   ALU 执行：result = rs1 + rs2
               pcOffset = PC + imm (对 ADD 无用)
                               ↓
周期 4 (MEM):  无内存操作，数据通过
               state = addrWaitReady
                               ↓
周期 5 (WB):   将 ALU 结果写入目的寄存器 rd
               nextPc = PC + 4
               → pcWBus：新 PC = 0x80000004
               → gprWbus：GPR[rd] = result
                               ↓
周期 6 (IF):   PC=0x80000004 → 取出下一条指令
```

### 8.2 分支指令 BEQ 执行（分支跳转）

```
周期 1 (IF):   取出 BEQ 指令
周期 2 (ID):   译码 BEQ，读取比较的两个寄存器
               pcCon = PC_OFFSET_B
周期 3 (EX):   ALU 执行相等比较：aluResult = (rs1 == rs2) ? 1 : 0
               pcOffset = PC + imm
周期 4 (MEM):  无内存操作
周期 5 (WB):   计算 DNPC：
               pcBranch = Mux(aluResult(0) ^ branchNot, 
                              pcOffset, pcPlus4)
               若相等且 branchNot=0：DNPC = PC + imm (跳转)
               若不相等或 branchNot=1：DNPC = PC + 4 (不跳转)
               → pcWBus：新 PC = DNPC
周期 6+ (IF):  使用新 PC 取指（可能旧指令在流水线中流出）
```

### 8.3 加载指令 LW 执行

```
周期 1-3: IF/ID/EX（同上）
         地址计算：aluResult = rs1 + imm

周期 4 (MEM - LSU):
  - state = addrWaitReady
  - 发起 AXI 读请求：ar_valid=1, ar_addr=aluResult
  - 等待存储器响应...
  - 存储器响应：r_valid=1, r_data=mem[address]
  - state = backWaitValid → addrWaitReady
  - 继续传递：lsBus.memRdata = r_data

周期 5 (WB):
  - regCon = RC_MEM
  - GPR[rd] = memRdata
  - nextPc = PC + 4
```

---

## 九、总结与后续优化方向

### 9.1 当前架构总结
- **类型**：顺序执行，单发射，五级流水线
- **指令集**：RV32I/RV32E
- **特点**：简洁、可验证、支持完整的异常处理
- **目标应用**：教学、验证、系统级仿真

### 9.2 可能的优化方向
1. **性能优化**
   - 添加分支预测器（减少分支延迟）
   - 指令缓存（I-Cache）和数据缓存（D-Cache）
   - 乱序执行（Out-of-Order Execution）
   - 超标量（多指令发射）

2. **功能扩展**
   - 浮点运算单元（FPU）
   - RISC-V 扩展指令集（M、A、D、C）
   - 虚拟内存（MMU）
   - 多核支持

3. **可靠性增强**
   - 奇偶校验保护（内存）
   - 错误检测与纠正（ECC）

4. **设计优化**
   - 功耗优化（时钟门控）
   - 物理设计（标准单元库流片）

---

**文档版本**：1.0  
**最后更新**：2026 年 1 月  
**项目标识**：YSYX-25080230
