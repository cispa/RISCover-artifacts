// -DCHECK_MEM -DMAX_SEQ_LEN=1 -DVECTOR
// aarch64

#define CHECK_DIS

#include <stdio.h>
#include <string.h>

#include "lib/runner.h"
#include "lib/util.h"

struct regs regs;

extern uint32_t instr_seq[];
/* uint32_t orig_instr_seq[] = {0x1e222820}; */
uint32_t orig_instr_seq[] = {0x1e622820};

asm(
    "instr_seq:\n\t"
            ".fill 1, 4, 0x1e622820\n\t"
        "nop\n\t"
        "nop\n\t"
        "nop\n\t"
        "nop\n\t"
        "nop\n\t"
        "nop\n\t"
);

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    #ifdef CHECK_DIS
    if (argc == 1) {
        if (memcmp(instr_seq, orig_instr_seq, sizeof(orig_instr_seq)) != 0) {
            printf("Compiled instruction sequence is not the same. Probably dis is messed up or missing an instruction.\n"
                   "If that is the case, simply use the signal variant (--sig), disable this check by passing any argument,\n"
                   "and call run_with_instr_seq with orig_instr_seq.\n");
            print_hexbuf((uint32_t*)orig_instr_seq, sizeof(orig_instr_seq)/sizeof(*orig_instr_seq));
            print_hexbuf((uint32_t*)instr_seq, sizeof(orig_instr_seq)/sizeof(*orig_instr_seq));
            exit(EXIT_FAILURE);
        }
    }
    #endif

    runner_init(1);

    // NOTE: If you want to setup some buffer for testing writes, do not
    // use memory on the stack since that is unmapped.
    regs.gp.x0 = 0x8;
    regs.gp.x1 = 0x1;
    regs.gp.x2 = 0x2;
    regs.gp.x3 = 0x0;
    regs.gp.x4 = 0xff;
    regs.gp.x5 = 0x8000000000000000;
    regs.gp.x6 = 0xff;
    regs.gp.x7 = 0x539;
    regs.gp.x8 = 0x7f;
    regs.gp.x9 = 0x0;
    regs.gp.x10 = 0x7fff;
    regs.gp.x11 = 0x539;
    regs.gp.x12 = 0xffffffffffffffff;
    regs.gp.x13 = 0xffffffff;
    regs.gp.x14 = 0x8000000000000000;
    regs.gp.x15 = 0xffffffffffffffff;
    regs.gp.x16 = 0xffffffff80000000;
    regs.gp.x17 = 0x7fffffff;
    regs.gp.x18 = 0x7fffffff;
    regs.gp.x19 = 0xff;
    regs.gp.x20 = 0x539;
    regs.gp.x21 = 0xffffffffffffffff;
    regs.gp.x22 = 0xffffffffffff8000;
    regs.gp.x23 = 0xff;
    regs.gp.x24 = 0xffffffff;
    regs.gp.x25 = 0xffffffffffffff80;
    regs.gp.x26 = 0x1;
    regs.gp.x27 = 0xffffffffffffff80;
    regs.gp.x28 = 0xffffffff;
    regs.gp.x29 = 0xffffffffffffff80;
    regs.gp.x30 = 0x7fffffffffffffff;
    regs.gp.sp = 0xff;
    ASSIGN_16(regs.vec.v0, 0x7fffffff, 0xffffffffffffff80)
    ASSIGN_16(regs.vec.v1, 0x7f, 0x7fff)
    ASSIGN_16(regs.vec.v2, 0xffff, 0xffffffff80000000)
    ASSIGN_16(regs.vec.v3, 0x2a, 0x8000000000000000)
    ASSIGN_16(regs.vec.v4, 0xff, 0x7fffffff)
    ASSIGN_16(regs.vec.v5, 0x2a, 0xffffffffffff8000)
    ASSIGN_16(regs.vec.v6, 0xff, 0x7fffffff)
    ASSIGN_8(regs.vec.v7, 0xffffffffffffffff)
    ASSIGN_16(regs.vec.v8, 0x1, 0x7fffffffffffffff)
    ASSIGN_16(regs.vec.v9, 0x2a, 0xffffffffffffffff)
    ASSIGN_16(regs.vec.v10, 0x7fffffffffffffff, 0xffff)
    ASSIGN_16(regs.vec.v11, 0x539, 0xffff)
    ASSIGN_16(regs.vec.v12, 0xffffffffffffff80, 0xffffffff80000000)
    ASSIGN_16(regs.vec.v13, 0x2, 0xffffffff80000000)
    ASSIGN_16(regs.vec.v14, 0x7fffffff, 0x7fff)
    ASSIGN_16(regs.vec.v15, 0x7fffffffffffffff, 0x8000000000000000)
    ASSIGN_16(regs.vec.v16, 0xff, 0x0)
    ASSIGN_16(regs.vec.v17, 0x7fffffffffffffff, 0xffffffff80000000)
    ASSIGN_16(regs.vec.v18, 0x7fff, 0x539)
    ASSIGN_16(regs.vec.v19, 0x7fffffff, 0xffffffffffffff80)
    ASSIGN_16(regs.vec.v20, 0xffff, 0xff)
    ASSIGN_16(regs.vec.v21, 0x539, 0xffffffffffffff80)
    ASSIGN_16(regs.vec.v22, 0x1, 0x7f)
    ASSIGN_16(regs.vec.v23, 0xffff, 0x0)
    ASSIGN_16(regs.vec.v24, 0x8000000000000000, 0xffffffff)
    ASSIGN_16(regs.vec.v25, 0xffff, 0xffffffffffffffff)
    ASSIGN_16(regs.vec.v26, 0xffffffffffff8000, 0x8000000000000000)
    ASSIGN_16(regs.vec.v27, 0xffffffff80000000, 0xffffffff)
    ASSIGN_16(regs.vec.v28, 0xff, 0xffffffff)
    ASSIGN_16(regs.vec.v29, 0xffffffffffff8000, 0xffff)
    ASSIGN_16(regs.vec.v30, 0x7fff, 0x8000000000000000)
    ASSIGN_8(regs.vec.v31, 0xff)

    static_assert(sizeof(regs.fp) == sizeof(regs.vec));
    regs.fp.d0.dbl = 8;
    regs.fp.d1.dbl = 2;
    regs.fp.d2.dbl = 3;

    struct result r = run_with_instr_seq((uint32_t*)orig_instr_seq, sizeof(orig_instr_seq)/sizeof(*orig_instr_seq));
    if (r.signum != 0) {
        printf("%s (%d)\n", strsignal(r.signum), r.signum);
        printf("si_code: %d\n", r.si_code);
        printf("si_addr: 0x%lx\n", r.si_addrr);
        printf("si_pc: 0x%lx\n", r.si_pc);
        #ifdef CHECK_MEM
        if (r.n_mem_changes == 0) {
            printf("no mem changes recorded\n");
        } else {
            printf("mem changes (%d):\n", r.n_mem_changes);
            printf("base               n    val\n");
            for (int i = 0; i < r.n_mem_changes; i++) {
                printf("0x%016lx %4d ", r.mem_changes[i].start, r.mem_changes[i].n);
                print_hex(r.mem_changes[i].val, r.mem_changes[i].n);
                printf("\n");
            }
        }
        #endif
    }
    print_diff(&regs, r.regs_result);
    free_result(&r);

    return 0;
}
