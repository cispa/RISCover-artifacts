#include "../regs.h"
#include <stdio.h>
#include <string.h>

const char* get_abi_name(unsigned i) {
    static const char* abi_names[] = {
        REGS_GP, "sp", "pstate",
    #if defined(FLOATS) || defined(VECTOR)
        "fpsr",
    #endif
    #ifdef FLOATS
        REGS_FP
    #endif
    #ifdef VECTOR
        REGS_VECTOR
    #endif
    };

    if (i < sizeof(abi_names)/sizeof(*abi_names)) {
        return abi_names[i];
    } else {
        exit(3);
    }
}

#if defined(FLOATS) || defined(VECTOR)
const char* get_abi_name_float(unsigned i) {
    static const char* abi_names[] = {
        REGS_GP, "sp", "pstate",
        "fpsr",
        REGS_FP
    };

    if (i < sizeof(abi_names)/sizeof(*abi_names)) {
        return abi_names[i];
    } else {
        exit(3);
    }
}
#endif

inline void print_reg_diff_help(reg* before, reg* after, const char* abi_name) {
    printf("%7s\t%016lx -> %016lx", abi_name, *before, *after);
}

void print_reg_diff(struct regs* regs_before, struct regs* regs_after) {
    LOOP_OVER_GP_DIFF(regs_before, regs_after,
        print_reg_diff_help(before, after, get_abi_name(abi_i));
        printf("\n");
    )
    if (regs_before->pstate != regs_after->pstate) {
        print_reg_diff_help(&regs_before->pstate, &regs_after->pstate, get_abi_name(getregindex(pstate)));
        printf("\n");
    }
#if defined(FLOATS) || defined(VECTOR)
    if (regs_before->fpsr != regs_after->fpsr) {
        print_reg_diff_help(&regs_before->fpsr, &regs_after->fpsr, get_abi_name(getregindex(fpsr)));
        printf("\n");
    }
  #ifdef VECTOR
    int printed_joined = 0;
  #endif
    LOOP_OVER_FP_DIFF(regs_before, regs_after,
  #ifdef VECTOR
        if (!printed_joined) {
            printf("    Joined floating regs:\n");
            printed_joined = 1;
        }
  #endif
        print_reg_diff_help(&before->u, &after->u, get_abi_name_float(abi_i));
        printf(", dbl: %lf -> %lf, flt: %f -> %f\n", before->dbl, after->dbl, before->flt, after->flt);
    )
  #endif
#ifdef VECTOR
    LOOP_OVER_VECTOR_REGS_DIFF(regs_before, regs_after,
        printf("%7s\t", get_abi_name(abi_i));
        print_vec((uint8_t*)before, sizeof(*before));
        printf(" -> ");
        print_vec((uint8_t*)after, sizeof(*after));
        printf("\n");
    )
#endif
#ifdef META
    printf("%7s\t%016lx -> %016lx\t%lu\n", "cycle", meta_pre.cycle, meta_post.cycle, meta_post.cycle-meta_pre.cycle);
#endif
}
