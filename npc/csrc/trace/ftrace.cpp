// ============================================================
// ftrace.cpp — 函数调用/返回追踪
// 对标 NEMU 的 utils/ftrace.c
// 通过解析 ELF32 符号表获取函数边界
// ============================================================
#include "trace.h"
#include <elf.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

static bool g_ftrace = false;

struct FuncSym {
    uint32_t addr;
    uint32_t size;
    std::string name;
};

static std::vector<FuncSym> g_funcs;
static int g_call_depth = 0;

static const FuncSym *lookup(uint32_t addr) {
    for (const auto &f : g_funcs) {
        if (addr >= f.addr && addr < f.addr + f.size) return &f;
    }
    return nullptr;
}

static void ftrace_init(const char *elf_path) {
    if (!elf_path) return;
    FILE *fp = fopen(elf_path, "rb");
    if (!fp) {
        printf("ftrace: cannot open ELF: %s\n", elf_path);
        return;
    }

    Elf32_Ehdr eh;
    if (fread(&eh, 1, sizeof(eh), fp) != sizeof(eh)) { fclose(fp); return; }
    if (memcmp(eh.e_ident, ELFMAG, SELFMAG) != 0 || eh.e_ident[EI_CLASS] != ELFCLASS32) {
        printf("ftrace: not a 32-bit ELF: %s\n", elf_path);
        fclose(fp); return;
    }

    std::vector<Elf32_Shdr> shdrs(eh.e_shnum);
    fseek(fp, eh.e_shoff, SEEK_SET);
    fread(shdrs.data(), sizeof(Elf32_Shdr), eh.e_shnum, fp);

    const Elf32_Shdr *symtab = nullptr;
    for (const auto &sh : shdrs) {
        if (sh.sh_type == SHT_SYMTAB) { symtab = &sh; break; }
    }
    if (!symtab) { printf("ftrace: no symbol table\n"); fclose(fp); return; }
    const Elf32_Shdr *strtab = &shdrs[symtab->sh_link];

    std::vector<char> strbuf(strtab->sh_size);
    fseek(fp, strtab->sh_offset, SEEK_SET);
    fread(strbuf.data(), 1, strtab->sh_size, fp);

    int sym_count = symtab->sh_size / sizeof(Elf32_Sym);
    std::vector<Elf32_Sym> syms(sym_count);
    fseek(fp, symtab->sh_offset, SEEK_SET);
    fread(syms.data(), sizeof(Elf32_Sym), sym_count, fp);

    g_funcs.clear();
    for (const auto &s : syms) {
        if (ELF32_ST_TYPE(s.st_info) != STT_FUNC || s.st_size == 0) continue;
        const char *name = strbuf.data() + s.st_name;
        if (!name || name[0] == '\0') continue;
        g_funcs.push_back({(uint32_t)s.st_value, (uint32_t)s.st_size, std::string(name)});
    }
    printf("ftrace: loaded %zu function symbols from %s\n", g_funcs.size(), elf_path);
    fclose(fp);
}

static inline uint32_t bits(uint32_t x, int hi, int lo) {
    return (x >> lo) & ((1u << (hi - lo + 1)) - 1);
}

static inline int32_t sign_ext(uint32_t val, int nbits) {
    int32_t s = (int32_t)(val << (32 - nbits));
    return s >> (32 - nbits);
}

void trace_enable_ftrace() { g_ftrace = true; }

// 由 itrace.cpp 调用
void ftrace_on_instruction(uint32_t pc, uint32_t inst, uint32_t rs1_val) {
    if (!g_ftrace) return;
    uint32_t opcode = bits(inst, 6, 0);

    if (opcode == 0x6f) { // JAL
        uint32_t imm = (bits(inst, 31, 31) << 20) |
                       (bits(inst, 30, 21) << 1) |
                       (bits(inst, 20, 20) << 11) |
                       (bits(inst, 19, 12) << 12);
        int32_t simm = sign_ext(imm, 21);
        uint32_t target = pc + (uint32_t)simm;
        const FuncSym *callee = lookup(target);
        for (int i = 0; i < g_call_depth; i++) printf("  ");
        if (callee) {
            printf("0x%08x: call %s@0x%08x\n", pc, callee->name.c_str(), target);
        } else {
            printf("0x%08x: call 0x%08x\n", pc, target);
        }
        g_call_depth++;
        return;
    }

    if (opcode == 0x67) { // JALR
        uint32_t rd = bits(inst, 11, 7);
        uint32_t rs1 = bits(inst, 19, 15);
        int32_t imm = sign_ext(bits(inst, 31, 20), 12);
        uint32_t target = (rs1_val + (uint32_t)imm) & ~1u;
        // ret 伪指令: jalr x0, x1, 0
        if (rd == 0 && rs1 == 1 && imm == 0) {
            if (g_call_depth > 0) g_call_depth--;
            for (int i = 0; i < g_call_depth; i++) printf("  ");
            printf("0x%08x: ret\n", pc);
        } else if (rd == 1) {
            const FuncSym *callee = lookup(target);
            for (int i = 0; i < g_call_depth; i++) printf("  ");
            if (callee) {
                printf("0x%08x: call %s@0x%08x\n", pc, callee->name.c_str(), target);
            } else {
                printf("0x%08x: call 0x%08x\n", pc, target);
            }
            g_call_depth++;
        }
    }
}

// 公共初始化入口
void ftrace_init_if_needed(const char *elf_path) {
    ftrace_init(elf_path);
}
