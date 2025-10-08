// -DCHECK_MEM -DMAX_SEQ_LEN=5 -DFLOATS -DVECTOR
// riscv64

#define CHECK_DIS

#include <stdio.h>
#include <string.h>

#include "lib/runner.h"
#include "lib/util.h"

struct regs regs;

extern uint32_t instr_seq[];
/* uint32_t orig_instr_seq[] = {0x2208053}; */
/* uint32_t orig_instr_seq[] = {0x308093}; */
uint32_t orig_instr_seq[] = {
0x2208053,
0x308093,
0x2100d7,
0x13,
0x13,
};

/* asm( */
/*     "instr_seq:\n\t" */
/*             ".fill 1, 4, 0x2208053\n\t" */
/*             /\* ".fill 1, 4, 0x308093\n\t" *\/ */
/*             ".fill 1, 4, 0x2100d7\n\t" */
/*         "nop\n\t" */
/*         "nop\n\t" */
/*         "nop\n\t" */
/*         "nop\n\t" */
/*         "nop\n\t" */
/*         "nop\n\t" */
/* ); */

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    /* #ifdef CHECK_DIS */
    /* if (argc == 1) { */
    /*     if (memcmp(instr_seq, orig_instr_seq, sizeof(orig_instr_seq)) != 0) { */
    /*         printf("Compiled instruction sequence is not the same. Probably dis is messed up or missing an instruction.\n" */
    /*                "If that is the case, simply use the signal variant (--sig), disable this check by passing any argument,\n" */
    /*                "and call run_with_instr_seq with orig_instr_seq.\n"); */
    /*         print_hexbuf((uint32_t*)orig_instr_seq, sizeof(orig_instr_seq)/sizeof(*orig_instr_seq)); */
    /*         print_hexbuf((uint32_t*)instr_seq, sizeof(orig_instr_seq)/sizeof(*orig_instr_seq)); */
    /*         exit(EXIT_FAILURE); */
    /*     } */
    /* } */
    /* #endif */

    runner_init(1);

    // NOTE: If you want to setup some buffer for testing writes, do not
    // use memory on the stack since that is unmapped.
    regs.gp.ra = 0x7f;
    regs.gp.sp = 0xffffffffffffffff;
    regs.gp.gp = 0xffffffff80000000;
    regs.gp.tp = 0x0;
    regs.gp.t0 = 0xff;
    regs.gp.t1 = 0x8000000000000000;
    regs.gp.t2 = 0xff;
    regs.gp.s0 = 0x539;
    regs.gp.s1 = 0x7f;
    regs.gp.a0 = 0x0;
    regs.gp.a1 = 0x7fff;
    regs.gp.a2 = 0x539;
    regs.gp.a3 = 0xffffffffffffffff;
    regs.gp.a4 = 0xffffffff;
    regs.gp.a5 = 0x8000000000000000;
    regs.gp.a6 = 0xffffffffffffffff;
    regs.gp.a7 = 0xffffffff80000000;
    regs.gp.s2 = 0x7fffffff;
    regs.gp.s3 = 0x7fffffff;
    regs.gp.s4 = 0xff;
    regs.gp.s5 = 0x539;
    regs.gp.s6 = 0xffffffffffffffff;
    regs.gp.s7 = 0xffffffffffff8000;
    regs.gp.s8 = 0xff;
    regs.gp.s9 = 0xffffffff;
    regs.gp.s10 = 0xffffffffffffff80;
    regs.gp.s11 = 0x1;
    regs.gp.t3 = 0xffffffffffffff80;
    regs.gp.t4 = 0xffffffff;
    regs.gp.t5 = 0xffffffffffffff80;
    regs.gp.t6 = 0x7fffffffffffffff;
    regs.fp.ft0.u = 0x7ff0000000000000;
    regs.fp.ft1.u = 0xffefffffffffffff;
    regs.fp.ft2.u = 0x800000;
    regs.fp.ft3.u = 0x8008000000000000;
    regs.fp.ft4.u = 0x7f800000;
    regs.fp.ft5.u = 0x80400000;
    regs.fp.ft6.u = 0x44a72000;
    regs.fp.ft7.u = 0x80800000;
    regs.fp.fs0.u = 0x4094e40000000000;
    regs.fp.fs1.u = 0x7fc00000;
    regs.fp.fa0.u = 0xfff8000000000000;
    regs.fp.fa1.u = 0xffc00000;
    regs.fp.fa2.u = 0x4045000000000000;
    regs.fp.fa3.u = 0x80800000;
    regs.fp.fa4.u = 0x7f800000;
    regs.fp.fa5.u = 0x7ff8000000000000;
    regs.fp.fa6.u = 0x4045000000000000;
    regs.fp.fa7.u = 0x7f800000;
    regs.fp.fs2.u = 0x80400000;
    regs.fp.fs3.u = 0x1;
    regs.fp.fs4.u = 0xff7fffff;
    regs.fp.fs5.u = 0x80000001;
    regs.fp.fs6.u = 0x80800000;
    regs.fp.fs7.u = 0x4000000000000000;
    regs.fp.fs8.u = 0x3f800000;
    regs.fp.fs9.u = 0x4045000000000000;
    regs.fp.fs10.u = 0x80800000;
    regs.fp.fs11.u = 0x80800000;
    regs.fp.ft8.u = 0x8000000000000001;
    regs.fp.ft9.u = 0x7fc00000;
    regs.fp.ft10.u = 0x7ff0000000000000;
    regs.fp.ft11.u = 0x80800000;
    ASSIGN_16(regs.vec.v0, 0x2, 0xffffffff80000000)
    ASSIGN_16(regs.vec.v1, 0x7fffffff, 0x7fff)
    ASSIGN_16(regs.vec.v2, 0x7fffffffffffffff, 0x8000000000000000)
    ASSIGN_16(regs.vec.v3, 0xff, 0x0)
    ASSIGN_16(regs.vec.v4, 0x7fffffffffffffff, 0xffffffff80000000)
    ASSIGN_16(regs.vec.v5, 0x7fff, 0x539)
    ASSIGN_16(regs.vec.v6, 0x7fffffff, 0xffffffffffffff80)
    ASSIGN_16(regs.vec.v7, 0xffff, 0xff)
    ASSIGN_16(regs.vec.v8, 0x539, 0xffffffffffffff80)
    ASSIGN_16(regs.vec.v9, 0x1, 0x7f)
    ASSIGN_16(regs.vec.v10, 0xffff, 0x0)
    ASSIGN_16(regs.vec.v11, 0x8000000000000000, 0xffffffff)
    ASSIGN_16(regs.vec.v12, 0xffff, 0xffffffffffffffff)
    ASSIGN_16(regs.vec.v13, 0xffffffffffff8000, 0x8000000000000000)
    ASSIGN_16(regs.vec.v14, 0xffffffff80000000, 0xffffffff)
    ASSIGN_16(regs.vec.v15, 0xff, 0xffffffff)
    ASSIGN_16(regs.vec.v16, 0xffffffffffff8000, 0xffff)
    ASSIGN_16(regs.vec.v17, 0x7fff, 0x8000000000000000)
    ASSIGN_8(regs.vec.v18, 0xff)
    ASSIGN_16(regs.vec.v19, 0x7f, 0xff)
    ASSIGN_16(regs.vec.v20, 0x7f, 0x8000000000000000)
    ASSIGN_16(regs.vec.v21, 0xffff, 0x7fffffffffffffff)
    ASSIGN_16(regs.vec.v22, 0xff, 0xff)
    ASSIGN_8(regs.vec.v23, 0x8000000000000000)
    ASSIGN_16(regs.vec.v24, 0x7f, 0x1)
    ASSIGN_16(regs.vec.v25, 0xffffffffffffffff, 0x0)
    ASSIGN_8(regs.vec.v26, 0x2)
    ASSIGN_16(regs.vec.v27, 0xffffffff, 0xffff)
    ASSIGN_16(regs.vec.v28, 0xffff, 0xffffffff)
    ASSIGN_16(regs.vec.v29, 0x7fffffff, 0xffffffffffffff80)
    ASSIGN_16(regs.vec.v30, 0xffffffffffffff80, 0x8000000000000000)
    ASSIGN_16(regs.vec.v31, 0xff, 0x7fffffff)

    regs.fp.f0.dbl = 8;
    regs.fp.f1.dbl = 2;
    regs.fp.f2.dbl = 3;

    ASSIGN_16(regs.vec.v0, 0, 1)
    ASSIGN_16(regs.vec.v1, 0, 5)
    ASSIGN_16(regs.vec.v2, 0, 2)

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
