#pragma once
// ============================================================
// npc.h — 平台 API
// SDB / trace / DiffTest 通过此接口与仿真交互
// 不暴露任何内部状态（DUT 指针、时钟、内存数组）
// ============================================================

#include <cstdint>

// 运行 n 个时钟周期
void npc_exec(uint64_t n);

// 打印 32 个通用寄存器
void npc_print_regs();

// 读物理内存一个字（SDB 的 x 命令 / DiffTest）
uint32_t npc_mem_read(uint32_t addr);

// 仿真是否已结束
bool npc_has_ended();

// DiffTest 接口：获取内存指针和参数
uint8_t *get_pmem();
uint32_t get_pmem_base();
uint32_t get_pmem_size();

// 读单个寄存器（DPI-C，定义在 sim.cpp）
extern "C" int npc_reg_read(int idx);

// 读取当前 PC（从 DUT 输出端口）
uint32_t npc_get_pc();

// 确保 DPI-C scope 已设置（svSetScope）
void ensure_scope();
// test
