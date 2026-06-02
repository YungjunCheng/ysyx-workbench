#include "npc.h"
#include "sim.h"
#include "sdb.h"
#include "trace.h"
#include "difftest.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <getopt.h>

static const char *elf_file = nullptr;
static const char *img_file = nullptr;
static const char *diff_so = nullptr;
static bool diff_enabled = false;

static int parse_args(int argc, char *argv[]) {
    const struct option table[] = {
        {"batch",  no_argument,       NULL, 'b'},
        {"itrace", no_argument,       NULL, 'i'},
        {"mtrace", no_argument,       NULL, 'm'},
        {"ftrace", no_argument,       NULL, 'f'},
        {"diff",   optional_argument, NULL, 'd'},
        {"elf",    required_argument, NULL, 'e'},
        {"help",   no_argument,       NULL, 'h'},
        {0, 0, NULL, 0},
    };
    int o;
    while ((o = getopt_long(argc, argv, "-bimfd::e:h", table, NULL)) != -1) {
        switch (o) {
            case 'b': sdb_set_batch_mode(); break;
            case 'i': trace_enable_itrace(); break;
            case 'm': trace_enable_mtrace(); break;
            case 'f': trace_enable_ftrace(); break;
            case 'd': diff_enabled = true; diff_so = optarg; break;
            case 'e': elf_file = optarg; break;
            case 1:   img_file = optarg; return 0;
            default:
                printf("Usage: %s [OPTION...] IMAGE\n\n", argv[0]);
                printf("  -b, --batch        run in batch mode (no SDB)\n");
                printf("  -i, --itrace       enable instruction trace\n");
                printf("  -m, --mtrace       enable memory trace\n");
                printf("  -f, --ftrace       enable function call trace\n");
                printf("  -d, --diff[=SO]    enable DiffTest with NEMU shared library\n");
                printf("  -e, --elf=FILE     ELF file for ftrace symbols\n");
                printf("  -h, --help         show this help\n");
                exit(0);
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    parse_args(argc, argv);
    init_sim(argc, argv);

    const char *path = load_program(img_file);
    if (!path && img_file) return 1;

    trace_init(elf_file, img_file);
    reset_dut(10);
    if (diff_enabled) difftest_init(diff_so);
    sdb_mainloop();

    cleanup_sim();
    return 0;
}
