// ============================================================
// sdb.cpp — 简易调试器
// 对标 NEMU 的 monitor/sdb/sdb.c
// 数据驱动的命令分发表：添加命令 = 写函数 + 加一行
// ============================================================
#include "sdb.h"
#include "npc.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static bool s_batch_mode = false;

void sdb_set_batch_mode() {
    s_batch_mode = true;
}

static bool parse_uint(const std::string &s, uint64_t &out) {
    char *endp = nullptr;
    out = std::strtoull(s.c_str(), &endp, 0);
    return endp && *endp == '\0';
}

static int cmd_help(const char *args);
static int cmd_c(const char *args);
static int cmd_si(const char *args);
static int cmd_info(const char *args);
static int cmd_x(const char *args);
static int cmd_q(const char *args);

static struct {
    const char *name;
    const char *description;
    int (*handler)(const char *);
} cmd_table[] = {
    { "help", "Display this help message",             cmd_help },
    { "c",    "Continue execution",                     cmd_c },
    { "si",   "Step N cycles (default 1)",              cmd_si },
    { "info", "Print registers (info r)",               cmd_info },
    { "x",    "Examine memory: x N ADDR",               cmd_x },
    { "q",    "Quit",                                   cmd_q },
};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))

static int cmd_help(const char *args) {
    if (args && *args) {
        for (size_t i = 0; i < NR_CMD; i++) {
            if (strcmp(args, cmd_table[i].name) == 0) {
                printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
                return 0;
            }
        }
        printf("Unknown command '%s'\n", args);
        return 0;
    }
    for (size_t i = 0; i < NR_CMD; i++) {
        printf("%-6s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
    return 0;
}

static int cmd_c(const char *args) {
    (void)args;
    npc_exec(UINT64_MAX);
    return 0;
}

static int cmd_si(const char *args) {
    uint64_t n = 1;
    if (args && *args) parse_uint(args, n);
    npc_exec(n);
    return 0;
}

static int cmd_info(const char *args) {
    if (!args || !*args) {
        printf("Usage: info r\n");
        return 0;
    }
    if (strcmp(args, "r") == 0) {
        npc_print_regs();
    } else {
        printf("Unknown subcommand '%s'. Usage: info r\n", args);
    }
    return 0;
}

static int cmd_x(const char *args) {
    if (!args || !*args) {
        printf("Usage: x N ADDR\n");
        return 0;
    }
    uint64_t n = 0, addr = 0;
    // 手动分割两个 token，不用 sscanf 避免格式问题
    std::string s(args);
    auto sp = s.find(' ');
    if (sp == std::string::npos) {
        printf("Usage: x N ADDR\n");
        return 0;
    }
    if (!parse_uint(s.substr(0, sp), n) || !parse_uint(s.substr(sp + 1), addr)) {
        printf("Invalid number\n");
        return 0;
    }
    for (uint64_t i = 0; i < n; i++) {
        uint32_t a = (uint32_t)(addr + i * 4);
        printf("0x%08x: 0x%08x\n", a, npc_mem_read(a));
    }
    return 0;
}

static int cmd_q(const char *args) {
    (void)args;
    return -1;  // 通知主循环退出
}

void sdb_mainloop() {
    if (s_batch_mode) {
        npc_exec(UINT64_MAX);
        return;
    }

    while (!npc_has_ended()) {
        printf("(npc) ");
        fflush(stdout);

        char line[256];
        if (!fgets(line, sizeof(line), stdin)) break;
        line[strcspn(line, "\n")] = '\0';

        // 提取命令名
        char cmd[64] = {};
        char *args = nullptr;
        sscanf(line, "%63s", cmd);
        if (strlen(cmd) < strlen(line)) {
            args = line + strlen(cmd) + 1;
            while (*args == ' ') args++;
            if (*args == '\0') args = nullptr;
        }

        // 线性搜索 cmd_table
        size_t i;
        for (i = 0; i < NR_CMD; i++) {
            if (strcmp(cmd, cmd_table[i].name) == 0) {
                if (cmd_table[i].handler(args) < 0) return;
                break;
            }
        }
        if (i == NR_CMD) {
            printf("Unknown command '%s'. Type 'help' for a list.\n", cmd);
        }
    }
}
