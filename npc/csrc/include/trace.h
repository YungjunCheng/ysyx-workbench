#pragma once
// ============================================================
// trace.h — 追踪基础设施接口
// 模式：先 enable → 再 init（对标 NEMU 的 CONFIG_* 宏）
// ============================================================

#include <cstdint>

// 开关（在 trace_init 之前调用）
void trace_enable_itrace();
void trace_enable_mtrace();
void trace_enable_ftrace();

// 初始化（在所有 enable 之后调用一次）
// elf_path 可为 NULL；若为 NULL 且提供了 img_path，会自动推导
void trace_init(const char *elf_path, const char *img_path);

// ---- DPI-C 回调：由 Verilog 端调用 ----
extern "C" void npc_itrace(int pc, int inst, int rs1_val);
extern "C" void npc_mtrace(int is_write, int addr, int data, int mask);
