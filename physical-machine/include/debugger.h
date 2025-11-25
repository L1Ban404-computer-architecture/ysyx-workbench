#ifndef __DEBUGGER_H__
#define __DEBUGGER_H__

#include <common.h>
#include <isa.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DebugInfo {
  CPU_state *cpu;
  Decode *s;

#if defined(CONFIG_MTRACE) || defined(CONFIG_DTRACE)
  bool in_mem_flag;
  bool paddrw_flag;
  bool paddrr_flag;
  word_t paddr;
  word_t len;
  word_t data;
  IFDEF(CONFIG_DTRACE, const char *dev_name);
#endif

#ifdef CONFIG_FTRACE
  bool call_flag;
  bool ret_flag;
#endif

#ifdef CONFIG_ETRACE
  bool exc_flag;
  bool mret_flag;
#endif

} DebugInfo;

/* ==================== SDB (Simple Debugger) API ==================== */
void init_sdb(void (*engine_exec_ptr)(uint64_t), void (*engine_quit_ptr)(void),
              void (*engine_stop_ptr)(void),
              word_t (*paddr_read_ptr)(paddr_t, int), CPU_state *cpu_ptr);
void sdb_mainloop(void);
void sdb_step(DebugInfo *s);

/* ==================== Trace API ==================== */
void init_trace(const char *elf_file, const char *trace_file);
void close_trace(void);
void ring_log_write(int target, const char *format, ...);
void fun_log_write(vaddr_t pc, vaddr_t dnpc, bool type);
void trace_step(DebugInfo *s);

/* ==================== DiffTest API ==================== */
void init_difftest(CPU_state *cpu, char *ref_so_file, uint8_t *pmem, int port);
bool difftest_step(DebugInfo *s);
void difftest_skip_ref(void);
void difftest_skip_dut(int nr_ref, int nr_dut);

#ifdef __cplusplus
}
#endif

#endif
