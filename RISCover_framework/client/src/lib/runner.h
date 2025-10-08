#pragma once

#include <setjmp.h>
#include <stdint.h>
#include <unistd.h>

#include "regs.h"
#include "cpuinfo.h"

struct mapping {
    uint64_t start;
    size_t n;
    int prot;
    uint8_t* val;
    uint8_t* rw_mapping;
    int fd;
};

#ifdef CHECK_MEM
struct mem_change {
    uint64_t start;
    uint32_t n;
    uint8_t* val;
};
#endif /* CHECK_MEM */

struct result {
    int signum;
    // TODO: why cant we use si_addr here?
    uint64_t si_addrr;
    uint64_t si_pc;
    // TODO: only si_code for sigill?
    int si_code;
    struct regs regs_result;
    #ifdef META
    struct meta meta;
    #endif
    #ifdef CHECK_MEM
    uint8_t n_mem_changes;
    struct mem_change* mem_changes;
    #endif /* CHECK_MEM */
};

struct result run_with_instr(const uint32_t instr);
struct result run_with_instr_seq(const uint32_t* instr, unsigned n, struct mapping* mappings, unsigned mappings_n);
unsigned run_with_instr_seq_full_seq(const uint32_t* instr, unsigned l, struct mapping* mappings, unsigned mappings_n, struct result* results);
void free_result(struct result* r);
int result_equal(const struct result* r1, const struct result* r2);
void print_diff(struct regs* regs_before, struct result* r);
void clean_memory_mappings();

void runner_init();

void log_input(FILE* file, uint32_t* instr_seq, unsigned n, const struct regs *regs_before, struct mapping* mappings, unsigned mappings_n);
void log_repro(FILE *file, struct result** results, unsigned n_results, uint32_t* instr_seq, unsigned n, const struct regs *regs_before, struct mapping* mappings, unsigned mappings_n, cpu_info* cpu);

void setup_memory_mapping(struct mapping* mapping);
void setup_memory_mappings(struct mapping* mappings, unsigned n);
void load_memory_mapping(struct mapping* mapping);
void load_memory_mappings(struct mapping* mappings, unsigned n);
void free_memory_mapping(struct mapping* mapping);
void free_memory_mappings(struct mapping* mappings, unsigned n);
