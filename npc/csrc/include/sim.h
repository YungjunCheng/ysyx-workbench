#pragma once
// ============================================================
// sim.h — 仿真引擎内部接口
// 仅 main.cpp 使用，不对外暴露
// ============================================================

#include <cstdint>

// 初始化仿真环境：创建 DUT、配置波形
void init_sim(int argc, char **argv);

// 复位 DUT
void reset_dut(int cycles);

// 清理仿真资源
void cleanup_sim();

// 加载程序镜像到物理内存；img_file 为 NULL 时加载默认小程序
// 返回实际加载的路径（可能为 NULL）
const char *load_program(const char *img_file);
