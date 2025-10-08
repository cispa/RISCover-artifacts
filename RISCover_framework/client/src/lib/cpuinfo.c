#include <unistd.h>

#include "cpuinfo.h"
#include "util.h"

uint32_t build_midr(cpu_info* cpu)
{
    uint32_t midr = 0;
    midr |= cpu->implementer   << MIDR_IMPLEMENTOR_SHIFT;
    midr |= cpu->architecture  << MIDR_ARCHITECTURE_SHIFT;
    midr |= cpu->variant       << MIDR_VARIANT_SHIFT;
    midr |= cpu->part          << MIDR_PARTNUM_SHIFT;
    midr |= cpu->revision      << MIDR_REVISION_SHIFT;
    return midr;
}

unsigned parse_cpu_possible() {
    FILE *fp = fopen("/sys/devices/system/cpu/possible", "r");
    if (!fp) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    char buf[256];
    if (!fgets(buf, sizeof(buf), fp)) {
        perror("fgets");
        fclose(fp);
        exit(EXIT_FAILURE);
    }
    fclose(fp);

    unsigned total = 0;
    // Tokenize the string using comma as delimiter.
    char *token = strtok(buf, ",");
    while (token) {
        // Trim any leading or trailing whitespace.
        while (*token == ' ' || *token == '\t')
            token++;

        char *dash = strchr(token, '-');
        if (dash) {
            // Range found, e.g., "3-10"
            int start, end;
            if (sscanf(token, "%d-%d", &start, &end) != 2) {
                fprintf(stderr, "Error parsing range: %s\n", token);
                exit(EXIT_FAILURE);
            }
            total += (end - start + 1);
        } else {
            // Single CPU id, count as 1.
            total += 1;
        }
        token = strtok(NULL, ",");
    }

    return total;
}

unsigned parse_cpuinfo(cpu_info* cpus, unsigned max_n) {
    assert(max_n <= MAX_CPUS);
    FILE *fp = fopen("/proc/cpuinfo", "r");
    if (!fp) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }
    char line[256];
    memset(cpus, 0, sizeof(*cpus)*max_n);
    int in_block = 0;
    unsigned cpu_count = 0;

    unsigned report_back_n = 0;

    while (fgets(line, sizeof(line), fp)) {
        // If blank line, then we have finished a block.
        if (line[0] == '\n') {
            if (cpu_count >= max_n) {
                break;
            }
            report_back_n = 0;
            continue;
        }

        if (sscanf(line, "processor%*[^0-9]%d", &cpus[cpu_count].processor) == 1) {
            // Assign defaults here
            cpus[cpu_count].architecture = 8; // the default for aarch64

            cpu_count++;
            report_back_n++;
            in_block = 1;
        } else if (in_block) {
            #define TRY_GET(key, c_name) \
                uint32_t c_name = 0; \
                res = sscanf(line, key"%*[ \t]: %i", &c_name); \
                if (res != 1) { \
                    res = sscanf(line, key"%*[ \t]: %i", &c_name); \
                } \
                if (res == 1) { \
                    for (unsigned l = 1; l < report_back_n+1; l++) { \
                        cpus[cpu_count-l].c_name = c_name; \
                    } \
                }

            int res;
            TRY_GET("CPU implementer", implementer)
            TRY_GET("CPU architecture", architecture)
            TRY_GET("CPU variant", variant)
            TRY_GET("CPU part", part)
            TRY_GET("CPU revision", revision)
        }
    }
    fclose(fp);

    for (unsigned i=0; i<cpu_count; i++) {
        cpus[i].midr = build_midr(&cpus[i]);
    }

    if (cpu_count == 0) {
        fprintf(stderr, "No CPU information found.\n");
        exit(EXIT_FAILURE);
    }

    // Verify that the number of CPUs matches the one from
    // /sys/devices/system/cpu/possible
    // This fails if parsing /proc/cpuinfo failed for some reason
    // Probably a different format (older kernel)
    // TODO: for now uncommented because this can break when CPUs are offline
    /* assert(parse_cpu_possible() == cpu_count); */

    char hostname[100];
    if (gethostname((char*)&hostname, sizeof(hostname)) == 0) {
        if (strcmp(hostname, "lab71") == 0) {
            cpu_count--;
        }
    }

#ifdef SINGLE_THREAD
    return 1;
#else
    return cpu_count;
#endif
}

/*
 * Clustering
 */

unsigned group_core_types(core_type* core_types, cpu_info* cpus, unsigned n_cpus) {
    unsigned n = 0;
    for (unsigned i = 0; i < n_cpus; i++) {
        int found = 0;
        // Try to find an existing core type that matches cpus[i]
        for (unsigned j = 0; j < n; j++) {
            if (cpus[i].midr == core_types[j].midr) {
                core_types[j].cpus[core_types[j].count++] = &cpus[i];
                found = 1;
                break;
            }
        }
        // If no match, create a new core type group.
        if (!found) {
            core_types[n].midr = cpus[i].midr;
            core_types[n].count = 1;
            core_types[n].cpus[0] = &cpus[i];
            n++;
        }
    }
    return n;
}

int try_pin_to_cpu(int cpu) {
    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(cpu, &mask);

    return sched_setaffinity(0, sizeof(mask), &mask) != -1;
}

void pin_to_cpu(int cpu) {
    // Try 10 times to pin the core and sleep in between.
    // The idea is that other spinning cores can hint the kernel to
    // take this core online again because of high load.
    unsigned tries = 10;
    for (unsigned i = 0; i < tries; i++) {
        if (try_pin_to_cpu(cpu)) {
            return;
        } else {
            if (i < tries - 1) {
                sleep(1);
            } else {
                // Last try so error out
                fprintf(stderr, "%d: sched_setaffinity failed; ", cpu);
                perror("");
                exit(EXIT_FAILURE);
            }
        }
    }
}

unsigned pin_to_random_core() {
    // NOTE: if segfault occurs here it's probably because we switched the stack and it got too big
    cpu_info cpus[MAX_CPUS];
    unsigned _num_cpus = parse_cpuinfo((cpu_info*)&cpus, MAX_CPUS);
    int core = rand() % _num_cpus;
    printf(COLOR_YELLOW"WARNING!"COLOR_RESET" Pinning to random core %d...\n\n", core);
    pin_to_cpu(core);
    return core;
}

unsigned pin_to_midr(uint32_t midr, unsigned prefered_core) {
    // NOTE: if segfault occurs here it's probably because we switched the stack and it got too big
    cpu_info cpus[MAX_CPUS];
    unsigned _num_cpus = parse_cpuinfo((cpu_info*)&cpus, MAX_CPUS);

    if (_num_cpus > prefered_core) {
        if (cpus[prefered_core].midr == midr) {
            printf("Pinning to MIDR %x and prefered core %d...\n", midr, prefered_core);
            pin_to_cpu(prefered_core);
            return prefered_core;
        }
    }

    core_type core_types[MAX_CPUS];
    unsigned num_core_types = group_core_types((core_type*)&core_types, (cpu_info*)&cpus, _num_cpus);

    // Try to find a core with the midr
    for (unsigned i=0; i<num_core_types; i++) {
        core_type* ct = &core_types[i];
        if (ct->midr == midr) {
            // Pick a random core
            int core = ct->cpus[rand() % ct->count]->processor;
            printf("Pinning to MIDR %x (core %d, prefered core was %d)...\n", midr, core, prefered_core);
            pin_to_cpu(core);
            return core;
        }
    }

    // Try to find a core where only the revision differs
    for (unsigned i=0; i<num_core_types; i++) {
        core_type* ct = &core_types[i];
        if ((ct->midr & (~((1<<MIDR_PARTNUM_SHIFT)-1))) == (midr & (~((1<<MIDR_PARTNUM_SHIFT)-1)))) {
            // Pick a random core
            int core = ct->cpus[rand() % ct->count]->processor;
            printf(COLOR_YELLOW"WARNING!"COLOR_RESET" Pinning to MIDR with different revision %x vs %x (core %d)...\n\n", ct->midr, midr, core);
            pin_to_cpu(core);
            return core;
        }
    }

    int core = rand() % _num_cpus;
    printf(COLOR_YELLOW"WARNING!"COLOR_RESET" Pinning to random different MIDR %x vs %x (core %d)...\n\n", cpus[core].midr, midr, core);
    pin_to_cpu(core);
    return core;
}

unsigned pin_core_type(core_type* ct) {
    cpu_info *cpu;
    for (unsigned i = 0; i < 30; i++) {
        cpu = ct->cpus[rand() % ct->count];
        printf("Pinning to MIDR %x (core %d)...\n", ct->midr, cpu->processor);
        if (try_pin_to_cpu(cpu->processor)) {
            return cpu->processor;
        }
        sleep(i);
    }
    fprintf(stderr, "Error: Couldn't pin to a core for MIDR %x\n", ct->midr);
    exit(EXIT_FAILURE);
}

int get_num_cpus() {
    cpu_info cpus[MAX_CPUS];
    return parse_cpuinfo((cpu_info*)&cpus, MAX_CPUS);
}
