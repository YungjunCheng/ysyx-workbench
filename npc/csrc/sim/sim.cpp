#include "Vtop.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include "npc.h"
#include "difftest.h"
#include <cstdio>
#include <cstdint>

// ---- 状态机（对标 NEMU 的 NEMUState）----
enum NpcState { NPC_STOP, NPC_RUNNING, NPC_END, NPC_ABORT };
static NpcState npc_state = NPC_STOP;

// ---- 仿真对象 ----
static Vtop *dut = nullptr;
static VerilatedVcdC *tfp = nullptr;
vluint64_t main_time = 0;
double sc_time_stamp() { return main_time; }

// ---- DPI-C: ebreak — Verilog 检测到 ebreak 时调用 ----
extern "C" void ebreak(int pc, int code) {
    if (npc_state == NPC_END) return;
    if (code == 0) {
        printf("HIT GOOD TRAP at pc = 0x%08x\n", (uint32_t)pc);
    } else {
        printf("HIT BAD TRAP at pc = 0x%08x\n", (uint32_t)pc);
    }
    npc_state = NPC_END;
    Verilated::gotFinish(true);
}

// ---- 时钟驱动 ----
static void single_cycle() {
    dut->clk = 0;
    dut->eval();
    if (tfp) tfp->dump(main_time);
    main_time++;

    dut->clk = 1;
    dut->eval();
    if (tfp) tfp->dump(main_time);
    main_time++;
}

// ---- 初始化 ----
void init_sim(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    dut = new Vtop;

    Verilated::traceEverOn(true);
    tfp = new VerilatedVcdC;
    dut->trace(tfp, 99);
    tfp->open("build/wave.vcd");
}

void reset_dut(int cycles) {
    dut->rst = 1;
    while (cycles-- > 0) single_cycle();
    dut->rst = 0;
}

void cleanup_sim() {
    if (tfp) { tfp->close(); delete tfp; }
    if (dut) { delete dut; }
}

// ---- DPI-C 导出：由 Verilog 端实现，C++ 端声明 ----
extern "C" int npc_reg_read(int idx);
#include "svdpi.h"

static bool scope_set = false;
void ensure_scope() {
    if (!scope_set) {
        svSetScope(svGetScopeFromName("TOP.top"));
        scope_set = true;
    }
}

// ---- 平台 API ----
void npc_exec(uint64_t n) {
    if (npc_state == NPC_END) return;
    if (n == 0) n = 1;
    npc_state = NPC_RUNNING;
    for (uint64_t i = 0; i < n && !Verilated::gotFinish(); i++) {
        single_cycle();
        // DiffTest: 每条指令执行后比较 DUT 和 REF 状态
        if (difftest_is_enabled() && !difftest_step()) {
            printf("DiffTest failed!\n");
            npc_state = NPC_ABORT;
            Verilated::gotFinish(true);
            return;
        }
    }
    npc_state = Verilated::gotFinish() ? NPC_END : NPC_STOP;
}

void npc_print_regs() {
    ensure_scope();
    for (int i = 0; i < 32; i++) {
        uint32_t val = (uint32_t)npc_reg_read(i);
        printf("x%-2d 0x%08x%s", i, val, (i % 4 == 3) ? "\n" : "  ");
    }
    if (32 % 4 != 0) printf("\n");
}

bool npc_has_ended() {
    return npc_state == NPC_END;
}

uint32_t npc_get_pc() {
    return dut ? (uint32_t)dut->pc : 0;
}
