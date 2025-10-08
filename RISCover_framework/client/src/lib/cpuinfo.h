#pragma once

#define _GNU_SOURCE
#include <sched.h>
#undef _GNU_SOURCE

#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_CPUS 256

/*
 * cpuinfo
 */

typedef struct {
    uint32_t processor;
    uint32_t implementer;
    uint32_t architecture;
    uint32_t variant;
    uint32_t part;
    uint32_t revision;
    uint32_t midr; // constructed from the others
} cpu_info;

/* linux/arch/arm64/kernel/cpuinfo.c */
/* linux/arch/arm64/include/asm/cputype.h */
#define MIDR_IMPLEMENTOR_SHIFT    24
#define MIDR_VARIANT_SHIFT        20
#define MIDR_ARCHITECTURE_SHIFT   16
#define MIDR_PARTNUM_SHIFT         4
#define MIDR_REVISION_SHIFT        0

uint32_t build_midr(cpu_info* cpu);
unsigned parse_cpu_possible();
unsigned parse_cpuinfo(cpu_info* cpus, unsigned max_n);

/*
 * Clustering
 */

typedef struct {
    uint32_t midr;
    unsigned count;
    cpu_info* cpus[MAX_CPUS];
} core_type;

unsigned group_core_types(core_type* core_types, cpu_info* cpus, unsigned n_cpus);
int try_pin_to_cpu(int cpu);
void pin_to_cpu(int cpu);
int get_num_cpus();
unsigned pin_to_random_core();
unsigned pin_to_midr(uint32_t midr, unsigned prefered_core);
unsigned pin_core_type(core_type* ct);
