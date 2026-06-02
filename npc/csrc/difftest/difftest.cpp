// ============================================================
// difftest.cpp — DiffTest 实现
// 通过 dlopen 加载 NEMU 共享库，每条指令后比较 DUT 和 REF 状态
// ============================================================

#include "difftest.h"
#include "npc.h"
#include <dlfcn.h>
#include <cstdio>
#include <cstdint>
#include <cstring>

// ---- NEMU DiffTest API 函数指针 ----
enum { DIFFTEST_TO_DUT = 0, DIFFTEST_TO_REF = 1 };

static void (*ref_difftest_memcpy)(uint32_t addr, void *buf, size_t n, bool direction) = nullptr;
static void (*ref_difftest_regcpy)(void *dut, bool direction) = nullptr;
static void (*ref_difftest_exec)(uint64_t n) = nullptr;
static void (*ref_difftest_init)(int port) = nullptr;

static bool difftest_enabled = false;

bool difftest_is_enabled() { return difftest_enabled; }

// 读取 NPC 的全部寄存器（32 GPR + PC = 33 个 uint32_t）
static void dut_get_regs(uint32_t *regs) {
    ensure_scope();  // 确保 DPI-C scope 已设置
    for (int i = 0; i < 32; i++) {
        regs[i] = (uint32_t)npc_reg_read(i);
    }
    regs[32] = npc_get_pc();
}

void difftest_init(const char *ref_so) {
    if (!ref_so) {
        ref_so = "../nemu/build/riscv32-nemu-interpreter-so";
    }

    // 1. 加载 NEMU 共享库
    void *handle = dlopen(ref_so, RTLD_LAZY);
    if (!handle) {
        printf("difftest: failed to load '%s': %s\n", ref_so, dlerror());
        return;
    }

    // 2. 解析 API 函数
    ref_difftest_init   = (void (*)(int))               dlsym(handle, "difftest_init");
    ref_difftest_memcpy = (void (*)(uint32_t, void*, size_t, bool))
                                                      dlsym(handle, "difftest_memcpy");
    ref_difftest_regcpy = (void (*)(void*, bool))      dlsym(handle, "difftest_regcpy");
    ref_difftest_exec   = (void (*)(uint64_t))         dlsym(handle, "difftest_exec");

    if (!ref_difftest_init || !ref_difftest_memcpy ||
        !ref_difftest_regcpy || !ref_difftest_exec) {
        printf("difftest: failed to resolve symbols\n");
        return;
    }

    // 3. 初始化 REF
    ref_difftest_init(0);

    // 4. 同步内存：NPC 的 pmem → REF
    uint8_t *pmem = get_pmem();
    uint32_t base = get_pmem_base();
    uint32_t size = get_pmem_size();
    ref_difftest_memcpy(base, pmem, size, DIFFTEST_TO_REF);

    // 5. 同步寄存器：NPC 的初始状态 → REF
    uint32_t regs[33];
    dut_get_regs(regs);
    ref_difftest_regcpy(regs, DIFFTEST_TO_REF);

    difftest_enabled = true;
    printf("difftest: initialized with '%s'\n", ref_so);
}

bool difftest_step() {
    if (!difftest_enabled) return true;

    // 1. 让 REF 执行 1 条指令
    ref_difftest_exec(1);

    // 2. 从 REF 读回寄存器
    uint32_t ref_regs[33];
    ref_difftest_regcpy(ref_regs, DIFFTEST_TO_DUT);

    // 3. 从 DUT 读取寄存器
    uint32_t dut_regs[33];
    dut_get_regs(dut_regs);

    // 4. 逐个比较
    for (int i = 0; i < 33; i++) {
        if (ref_regs[i] != dut_regs[i]) {
            printf("\nDiffTest mismatch at PC = 0x%08x\n", dut_regs[32]);
            if (i < 32) {
                printf("  x%d: REF = 0x%08x, DUT = 0x%08x\n", i, ref_regs[i], dut_regs[i]);
            } else {
                printf("  PC: REF = 0x%08x, DUT = 0x%08x\n", ref_regs[32], dut_regs[32]);
            }
            return false;
        }
    }
    return true;
}
