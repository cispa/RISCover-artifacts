#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <sys/mman.h>

int main() {
    uint64_t dummy[128];

    uint64_t* non_aligned_ptr = (uint64_t*)((uint8_t*)dummy+4);

    *non_aligned_ptr = 10;
    printf("value at non_aligned_ptr should be 10, is: %ld\n", *non_aligned_ptr);

    asm volatile("sd zero, 0x0(%0)\n" :: "r"(non_aligned_ptr));
    printf("value at non_aligned_ptr should be  0, is: %ld\n", *non_aligned_ptr);
}
