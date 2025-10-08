// FLAGS
// ARCH

#include <stdio.h>
#include <time.h>
// For strsignal
#define _GNU_SOURCE
#include <string.h>
#undef _GNU_SOURCE

#include "lib/runner.h"
#include "lib/cpuinfo.h"
#include "lib/maps.h"

struct regs regs;
MAPPINGS

uint32_t orig_instr_seq[] = {INSTR_SEQ};

// NOTE: Comment here to use the original bytes
// instead of the assembled instructions.
#define USE_ASSEMBLED

#ifndef USE_ASSEMBLED
uint32_t* target_seq = orig_instr_seq;
unsigned  target_seq_n = asizeof(orig_instr_seq);
#else
extern uint32_t assembled_instr_seq[];
extern uint32_t assembled_instr_seq_end[];
uint32_t* target_seq = assembled_instr_seq;
unsigned  target_seq_n;

// NOTE: Comment here if you don't want to check the assembled
// bytes against the original ones.
#define CHECK_DIS

asm(
    ".global assembled_instr_seq\n"
    ".global assembled_instr_seq_end\n"
    "assembled_instr_seq:\n\t"
INSTR_DIS
    "assembled_instr_seq_end:\n\t"
);
#endif

int cpu_core = CPU_CORE;
uint32_t cpu_midr = CPU_MIDR;

__attribute__((noreturn)) void run() {
    if (cpu_midr != 0) {
        pin_to_midr(cpu_midr, cpu_core);
    } else if (cpu_core >= 0) {
        printf("Pinning to core %d...\n", cpu_core);
        pin_to_cpu(cpu_core);
    } else {
        pin_to_random_core();
    }

    runner_init();

REGS

    setup_memory_mappings((struct mapping*)&mappings, asizeof(mappings));
    load_memory_mappings((struct mapping*)&mappings, asizeof(mappings));

    struct result r = run_with_instr_seq(target_seq, target_seq_n, (struct mapping*)&mappings, asizeof(mappings));
    if (r.signum != 0) {
        printf("%s (%d)\n", strsignal(r.signum), r.signum);
        printf("si_code: %d\n", r.si_code);
        printf("si_addr: 0x%lx\n", r.si_addrr);
        printf("si_pc: 0x%lx\n", r.si_pc);
    }
    print_diff(&regs, &r);
    free_result(&r);

    exit(0);
}

int main(int argc, char** argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "core") == 0 && i + 1 < argc) {
            cpu_core = atoi(argv[++i]);
        } else if (strcmp(argv[i], "midr") == 0 && i + 1 < argc) {
            cpu_midr = strtoul(argv[++i], NULL, 0);
        } else {
            fprintf(stderr, "Unknown or malformed argument: %s\n", argv[i]);
            exit(EXIT_FAILURE);
        }
    }

#ifdef USE_ASSEMBLED
    target_seq_n = assembled_instr_seq_end-assembled_instr_seq;
#endif

#ifdef CHECK_DIS
    if (memcmp(target_seq, orig_instr_seq, sizeof(orig_instr_seq)) != 0) {
        printf("Compiled instruction sequence is not the same. Probably dis is messed up or missing an instruction.\n"
                "You can ignore this warning by commenting out #define CHECK_DIS above.\n");
        print_hexbuf((uint32_t*)orig_instr_seq, sizeof(orig_instr_seq)/sizeof(*orig_instr_seq));
        print_hexbuf((uint32_t*)target_seq, sizeof(orig_instr_seq)/sizeof(*orig_instr_seq));
        exit(EXIT_FAILURE);
    }
#endif

    // For picking a random core
    srand(time(NULL));

    clean_memory_mappings();
    switch_stack(STACK_ADDR, &run);
}

MAPPING_VALUES
