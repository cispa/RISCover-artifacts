// -DMAX_SEQ_LEN=20 -DFLOATS
// aarch64

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lib/aarch64/regs.h"
#include "lib/runner.h"
#include "lib/util.h"

struct regs regs;

extern char instr_seq[];

/* void _instr() { */
    asm (\
        "instr_seq:\n\t" \
            "MRS X6, tpidr_el0\n"
            "cmp x0, x1\n"
            "mrs x7, nzcv\n"
            "fadd d1, d0, d1\n\t"
            /* "str d0, [x1], #1\n\t" */
            "add x0, x1, #1\n\t"
            "mov sp, x0\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            "fmul d2, d2, d2\n\t"
            /* ".fill 1, 4, 0\n\t" */
            "fmul d2, d2, d2\n\t"
            "mov sp, x0\n\t"
            "mov sp, x0\n\t"
            "mov sp, x0\n\t"
            "mov sp, x0\n\t"
            "mov sp, x0\n\t"
            /* "mov x1, x0\n\t" */
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t");
/* } */


int main(int argc, char** argv) {
    (void)argv;
    (void)argc;
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    // NOTE: If you want to setup some buffer for testing writes, do not
    // use memory on the stack since that is unmapped.
    regs.gp.x0 = 0x539;
    regs.gp.x1 = 0x4;
    regs.gp.x6 = 0xfffffffffff;
    regs.gp.x7 = 0xfffffffffff;

    regs.fp.d0.dbl = 10.0;
    regs.fp.d1.dbl = 20.0;
    regs.fp.d2.dbl = 44.0;

    runner_init(1);
    struct result r = run_with_instr_seq((uint32_t*)instr_seq, 20);
    if (r.signum != 0) {
        printf("%s (%d)\n", strsignal(r.signum), r.signum);
        printf("si_code: %d\n", r.si_code);
        printf("si_addr: 0x%lx\n", r.si_addrr);
        printf("si_pc: 0x%lx\n", r.si_pc);
    }
    print_diff(&regs, r.regs_result);
}
