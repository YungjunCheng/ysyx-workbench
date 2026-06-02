#pragma once
// ============================================================
// difftest.h — DiffTest 接口
// 通过 dlopen 加载 NEMU 共享库，每条指令后比较 DUT 和 REF 状态
// ============================================================

#include <cstdint>

// 初始化 DiffTest：加载 NEMU 共享库，同步内存和寄存器
// ref_so: NEMU 共享库路径（NULL 时使用默认路径）
void difftest_init(const char *ref_so);

// 执行一步 DiffTest：REF 执行 1 条指令，然后比较寄存器
// 返回 true 表示一致，false 表示不一致（并打印错误信息）
bool difftest_step();

// DiffTest 是否已启用
bool difftest_is_enabled();
