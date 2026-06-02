#include "trace.h"
#include <cstdio>
#include <cstdint>

static bool g_mtrace = false;

void trace_enable_mtrace() { g_mtrace = true; }

// DPI-C 回调：每次 pmem_read / pmem_write 时由 Verilog 调用
extern "C" void npc_mtrace(int is_write, int addr, int data, int mask) {
    if (!g_mtrace) return;
    uint32_t uaddr = (uint32_t)addr;
    uint32_t udata = (uint32_t)data;
    uint8_t umask = (uint8_t)mask;
    int len = 0;
    for (int i = 0; i < 4; i++) {
        if (umask & (1u << i)) len++;
    }
    if (len == 0) len = 4;
    if (is_write) {
        printf("mtrace: write addr=0x%08x len=%d data=0x%08x\n", uaddr, len, udata);
    } else {
        printf("mtrace: read  addr=0x%08x len=%d data=0x%08x\n", uaddr, len, udata);
    }
}
