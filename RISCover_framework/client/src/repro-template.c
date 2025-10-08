// FLAGS
// ARCH

#define CHECK_DIS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lib/regs.h"
#include "lib/util.h"

struct regs regs;
struct regs _regs_result;
struct regs _regs_restore;

extern uint32_t instr_seq[];
uint32_t orig_instr_seq[] = {INSTR_SEQ};

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    printf("Warning: This template does not pin the CPU core in any way. Do that manually with taskset.\n\n");

    #ifdef CHECK_DIS
    if (argc == 1) {
        if (memcmp(instr_seq, orig_instr_seq, sizeof(orig_instr_seq)) != 0) {
            printf("Compiled instruction sequence is not the same. Probably dis is messed up or missing an instruction.\n"
                   "If that is the case, use the signal variant (remove --no-sig) and follow the guide there.\n");
            print_hexbuf((uint32_t*)orig_instr_seq, sizeof(orig_instr_seq)/sizeof(*orig_instr_seq));
            print_hexbuf((uint32_t*)instr_seq, sizeof(orig_instr_seq)/sizeof(*orig_instr_seq));
            exit(EXIT_FAILURE);
        }
    }
    #endif

REGS

    INCLUDE_REG_MACROS();
    SAVE_STATE_EXTENDED(_regs_restore);
    RESTORE_STATE_EXTENDED(regs);

    asm volatile(
        ".global instr_seq\n"
        "instr_seq:\n\t"
INSTR_DIS
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
    );

    SAVE_STATE_EXTENDED(_regs_result);
    RESTORE_STATE_EXTENDED(_regs_restore);

    print_reg_diff(&regs, &_regs_result);

    return 0;
}
