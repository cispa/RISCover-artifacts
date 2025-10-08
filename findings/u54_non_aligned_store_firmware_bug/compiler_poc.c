#include <stdint.h>
#include <stdio.h>

int main(int argc, char *argv[]) {
    struct __attribute__((packed)) example_struct {
        uint32_t dummy;
        uint64_t non_aligned_struct_member;
    };
    // An example struct with a non-aligned member
    struct example_struct ex;

    *(volatile uint64_t*)&ex.non_aligned_struct_member = 10;
    printf("non_aligned_struct_member value should be 10, is: %ld\n", ex.non_aligned_struct_member);
    *(volatile uint64_t*)&ex.non_aligned_struct_member = 0;
    printf("non_aligned_struct_member value should be  0, is: %ld\n", ex.non_aligned_struct_member);
    return 0;
}
