// ============================================================
// itrace.cpp — 指令追踪（Capstone 反汇编）
// 对标 NEMU 的 utils/disasm.cc
// 通过 dlopen 加载 Capstone，避免编译期依赖
// ============================================================
#include "trace.h"
#include <capstone/capstone.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <string>

static bool g_itrace = false;
static csh g_cs_handle;
static bool g_disasm_ready = false;

// dlopen 函数指针
static size_t (*cs_disasm_dl)(csh, const uint8_t *, size_t, uint64_t, size_t, cs_insn **) = nullptr;
static void (*cs_free_dl)(cs_insn *, size_t) = nullptr;

// CAPSTONE_LIB 由 Makefile 通过 -D 注入，源码不硬编码路径
#ifndef CAPSTONE_LIB
#define CAPSTONE_LIB "libcapstone.so"
#endif

static void disasm_init() {
    if (g_disasm_ready) return;
    void *dl = dlopen(CAPSTONE_LIB, RTLD_LAZY);
    if (!dl) {
        printf("itrace: failed to open capstone: %s\n", CAPSTONE_LIB);
        return;
    }

    auto cs_open_dl = (cs_err (*)(cs_arch, cs_mode, csh *))dlsym(dl, "cs_open");
    cs_disasm_dl = (size_t (*)(csh, const uint8_t *, size_t, uint64_t, size_t, cs_insn **))
        dlsym(dl, "cs_disasm");
    cs_free_dl = (void (*)(cs_insn *, size_t))dlsym(dl, "cs_free");
    if (!cs_open_dl || !cs_disasm_dl || !cs_free_dl) {
        printf("itrace: failed to resolve capstone symbols\n");
        return;
    }

    if (cs_open_dl(CS_ARCH_RISCV, (cs_mode)(CS_MODE_RISCV32 | CS_MODE_RISCVC), &g_cs_handle) != CS_ERR_OK) {
        printf("itrace: cs_open failed\n");
        return;
    }
    g_disasm_ready = true;
}

static void disassemble(char *out, size_t out_sz, uint32_t pc, uint32_t inst) {
    if (!g_disasm_ready) {
        snprintf(out, out_sz, "0x%08x", inst);
        return;
    }
    uint8_t code[4] = {
        (uint8_t)(inst & 0xff),
        (uint8_t)((inst >> 8) & 0xff),
        (uint8_t)((inst >> 16) & 0xff),
        (uint8_t)((inst >> 24) & 0xff)
    };
    cs_insn *insn = nullptr;
    size_t count = cs_disasm_dl(g_cs_handle, code, sizeof(code), pc, 1, &insn);
    if (count == 0) {
        snprintf(out, out_sz, "invalid");
        return;
    }
    int ret = snprintf(out, out_sz, "%s", insn->mnemonic);
    if (insn->op_str[0] != '\0') {
        snprintf(out + ret, out_sz - (size_t)ret, "\t%s", insn->op_str);
    }
    cs_free_dl(insn, count);
}

void trace_enable_itrace() { g_itrace = true; }

// 自动推导 ELF 路径：test.bin → test.elf
static std::string derive_elf_path(const char *img_path) {
    if (!img_path) return "";
    std::string s(img_path);
    if (s.size() >= 4 && s.substr(s.size() - 4) == ".bin")
        s.replace(s.size() - 4, 4, ".elf");
    else
        s += ".elf";
    std::ifstream test(s);
    return test.good() ? s : "";
}

// 公共初始化入口（对标 NEMU 的 init_disasm）
void trace_init(const char *elf_path, const char *img_path) {
    if (g_itrace) disasm_init();
    // ftrace 需要 ELF 符号表：优先用显式指定的路径，否则自动推导
    std::string derived;
    if (!elf_path) {
        derived = derive_elf_path(img_path);
        if (!derived.empty()) elf_path = derived.c_str();
    }
    extern void ftrace_init_if_needed(const char *);
    ftrace_init_if_needed(elf_path);
}

extern void ftrace_on_instruction(uint32_t pc, uint32_t inst, uint32_t rs1_val);

// DPI-C 回调：每个时钟上升沿由 Verilog 调用
extern "C" void npc_itrace(int pc, int inst, int rs1_val) {
    if (!g_itrace) return;
    uint32_t upc = (uint32_t)pc;
    uint32_t uinst = (uint32_t)inst;
    char buf[128];
    disassemble(buf, sizeof(buf), upc, uinst);
    printf("0x%08x: %08x  %s\n", upc, uinst, buf);
    ftrace_on_instruction(upc, uinst, (uint32_t)rs1_val);
}
