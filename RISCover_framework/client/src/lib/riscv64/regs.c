#include "../regs.h"
#include <stdio.h>
#include <string.h>
#include <stddef.h>

const char* get_abi_name(unsigned i) {
    static const char* abi_names[] = {
        REGS_BEFORE_SP, "sp", REGS_AFTER_SP, "s0", REGS_AFTER_S0, "fcsr", REGS_FP, REGS_VECTOR
    };

    if (i < sizeof(abi_names)/sizeof(*abi_names)) {
        return abi_names[i];
    } else {
        exit(3);
    }
}

#ifdef FLOATS
const char* get_abi_name_float(unsigned i) {
    return get_abi_name(i);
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
#ifdef FLOATS
    if (regs_before->fcsr != regs_after->fcsr) {
        print_reg_diff_help(&regs_before->fcsr, &regs_after->fcsr, get_abi_name(getregindex(fcsr)));
        printf("\n");
    }
    LOOP_OVER_FP_DIFF(regs_before, regs_after,
        print_reg_diff_help(&before->u, &after->u, get_abi_name(abi_i));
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
// TODO: pass in somehow or implement print_meta_diff
/* #ifdef META */
/*     printf("%7s\t%016lx -> %016lx\t%lu\n", "instret", meta_pre.instret, meta_post.instret, meta_post.instret-meta_pre.instret); */
/*     printf("%7s\t%016lx -> %016lx\t%lu\n", "cycle", meta_pre.cycle, meta_post.cycle, meta_post.cycle-meta_pre.cycle); */
/* #endif */
}
