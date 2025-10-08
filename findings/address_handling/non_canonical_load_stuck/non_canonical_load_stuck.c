#include <stdio.h>
#include <assert.h>
#include <sys/mman.h>

int main() {
    #define VALID_POINTER 0x860000
    void* res = mmap((void*)VALID_POINTER, 4096, PROT_READ|PROT_WRITE, MAP_ANONYMOUS|MAP_PRIVATE|MAP_FIXED|MAP_FIXED_NOREPLACE, -1, 0);
    assert(res == (void*)VALID_POINTER);
    printf("On a non-vulnerable CPU, this should segfault. On a vulnerable CPU, this program never terminates...\n");
    *((volatile int*)((1ull<<40)+VALID_POINTER)) = 10;
}
