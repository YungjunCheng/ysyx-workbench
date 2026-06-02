// 职责：内存数组、DPI-C 读写、镜像加载
// 对标 NEMU 的 memory/paddr.c
// ============================================================

#include "npc.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <fstream>

static constexpr uint32_t kPmemBase = 0x80000000u;
static constexpr uint32_t kPmemSize = 8 * 1024 * 1024;
static uint8_t pmem[kPmemSize];

// ---- DPI-C: pmem_read — Verilog 通过此函数读内存 ----
extern "C" int pmem_read(int raddr) {
    uint32_t addr = (uint32_t)raddr & ~0x3u;
    if (addr < kPmemBase) return 0;
    uint32_t off = addr - kPmemBase;
    if (off + 3 >= kPmemSize) return 0;
    uint32_t data = 0;
    data |= (uint32_t)pmem[off + 0] << 0;
    data |= (uint32_t)pmem[off + 1] << 8;
    data |= (uint32_t)pmem[off + 2] << 16;
    data |= (uint32_t)pmem[off + 3] << 24;
    return (int)data;
}

// ---- DPI-C: pmem_write — Verilog 通过此函数写内存 ----
extern "C" void pmem_write(int waddr, int wdata, char wmask) {
    uint32_t addr = (uint32_t)waddr & ~0x3u;
    if (addr < kPmemBase) return;
    uint32_t off = addr - kPmemBase;
    if (off + 3 >= kPmemSize) return;
    uint32_t data = (uint32_t)wdata;
    uint8_t mask = (uint8_t)wmask;
    for (int i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            pmem[off + i] = (uint8_t)((data >> (i * 8)) & 0xff);
        }
    }
}

// ---- DiffTest 接口 ----
uint8_t *get_pmem() { return pmem; }
uint32_t get_pmem_base() { return kPmemBase; }
uint32_t get_pmem_size() { return kPmemSize; }

// ---- 平台 API: npc_mem_read — SDB 的 x 命令使用 ----
uint32_t npc_mem_read(uint32_t addr) {
    uint32_t aligned = addr & ~0x3u;
    if (aligned < kPmemBase) return 0;
    uint32_t off = aligned - kPmemBase;
    if (off + 3 >= kPmemSize) return 0;
    uint32_t data = 0;
    data |= (uint32_t)pmem[off + 0] << 0;
    data |= (uint32_t)pmem[off + 1] << 8;
    data |= (uint32_t)pmem[off + 2] << 16;
    data |= (uint32_t)pmem[off + 3] << 24;
    return data;
}

// ---- 镜像加载 ----
static bool load_image(const char *path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) {
        printf("Failed to open image: %s\n", path);
        return false;
    }
    ifs.seekg(0, std::ios::end);
    std::streamsize size = ifs.tellg();
    ifs.seekg(0, std::ios::beg);
    if (size <= 0 || (uint32_t)size > kPmemSize) {
        printf("Image too large: %ld bytes\n", (long)size);
        return false;
    }
    ifs.read(reinterpret_cast<char *>(pmem), size);
    printf("Loaded image: %s (%ld bytes)\n", path, (long)size);
    return true;
}

static void load_default_program() {
    pmem_write(kPmemBase + 0x0, 0x00100093, 0xf);  // addi x1, x0, 1
    pmem_write(kPmemBase + 0x4, 0x00208113, 0xf);  // addi x2, x1, 2
    pmem_write(kPmemBase + 0x8, 0x00310193, 0xf);  // addi x3, x2, 3
    pmem_write(kPmemBase + 0xc, 0x00100073, 0xf);  // ebreak
}

const char *load_program(const char *img_file) {
    std::memset(pmem, 0, sizeof(pmem));
    if (img_file) {
        if (!load_image(img_file)) return nullptr;
    } else {
        load_default_program();
    }
    return img_file;
}
