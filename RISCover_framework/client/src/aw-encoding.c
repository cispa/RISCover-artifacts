// NOTE: compile with any vector extension, e.g., -march="rv64gzve64x"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stdio.h>

#include "lib/runner.h"
#include "lib/util.h"

size_t get_physical_address(size_t vaddr) {
    if (geteuid() != 0) {
        printf("Getting the physical address requires using sudo/root.\n");
        exit(EXIT_FAILURE);
    }
    int fd = open("/proc/self/pagemap", O_RDONLY);
    uint64_t virtual_addr = (uint64_t)vaddr;
    size_t value = 0;
    off_t offset = (virtual_addr / 4096) * sizeof(value);
    int got = pread(fd, &value, sizeof(value), offset);
    if(got != sizeof(value)) {
        return 0;
    }
    close(fd);
    return (value << 12) | ((size_t)vaddr & 0xFFFULL);
}

static inline void maccess(void *addr) {
  asm volatile("ld a7, (%0)" : : "r"(addr) : "a7", "memory");
}

char __attribute__((aligned(4096))) buffer[2<<20];

static void evict() {
    for (unsigned i = 0; i < sizeof(buffer); i+=4096) {
        maccess(&buffer[i]);
    }
    asm volatile("fence\n\t");
}

/* __attribute__((naked, noreturn)) void _instr() { */
/*     asm volatile(\ */
/*         "instr_seq:\n\t" \ */
/*             /\* "vsetvli x0, x0, e8, m1\n\t" *\/ */
/*             /\* "vmv.v.x v8, t0\n\t" *\/ */
/*             "vsetvli x0, x0, e16, m1\n\t" */
/*             /\* vse1024.v v1, 0(gp) *\/ */
/*             ".fill 1, 4, 0xf201f0a7\n\t" */
/*         ::: ALL_CLOBBERS); */
/* } */

struct regs regs = {
     .vec.v0  = INIT_16(0, 0x00),
     .vec.v1  = INIT_16(0, 0x01),
     .vec.v2  = INIT_16(0, 0x02),
     .vec.v3  = INIT_16(0, 0x03),
     .vec.v4  = INIT_16(0, 0x04),
     .vec.v5  = INIT_16(0, 0x05),
     .vec.v6  = INIT_16(0, 0x06),
     .vec.v7  = INIT_16(0, 0x07),
     .vec.v8  = INIT_16(0, 0x08),
     .vec.v9  = INIT_16(0, 0x09),
    .vec.v10  = INIT_16(0, 0x0a),
    .vec.v11  = INIT_16(0, 0x0b),
    .vec.v12  = INIT_16(0, 0x0c),
    .vec.v13  = INIT_16(0, 0x0d),
    .vec.v14  = INIT_16(0, 0x0e),
    .vec.v15  = INIT_16(0, 0x0f),
    .vec.v16  = INIT_16(0, 0x10),
    .vec.v17  = INIT_16(0, 0x11),
    .vec.v18  = INIT_16(0, 0x12),
    .vec.v19  = INIT_16(0, 0x13),
    .vec.v20  = INIT_16(0, 0x14),
    .vec.v21  = INIT_16(0, 0x15),
    .vec.v22  = INIT_16(0, 0x16),
    .vec.v23  = INIT_16(0, 0x17),
    .vec.v24  = INIT_16(0, 0x18),
    .vec.v25  = INIT_16(0, 0x19),
    .vec.v26  = INIT_16(0, 0x1a),
    .vec.v27  = INIT_16(0, 0x1b),
    .vec.v28  = INIT_16(0, 0x1c),
    .vec.v29  = INIT_16(0, 0x1d),
    .vec.v30  = INIT_16(0, 0x1e),
    .vec.v31  = INIT_16(0, 0x1f),
};

uint32_t set_rd(uint32_t i, uint8_t v) {
    assert(v <= 31);
    i &= ~(((1<<5)-1)<<7);
    i |= (v << 7);
    return i;
}

uint32_t set_rs1(uint32_t i, uint8_t v) {
    assert(v <= 31);
    i &= ~(((1<<5)-1)<<15);
    i |= (v << 15);
    return i;
}

uint32_t set_funct3(uint32_t i, uint8_t v) {
    assert(v < (1<<3));
    i &= ~(((1<<3)-1)<<12);
    i |= (v << 12);
    return i;
}

uint32_t set_xxx(uint32_t i, uint16_t v) {
    // TODO: dont use assert
    assert(v < (1<<12));
    i &= ~(((1<<12)-1)<<20);
    i |= (v << 20);
    return i;
}

uint32_t set_nf(uint32_t i, uint8_t nf) {
    assert(nf < (1<<3));
    i &= ~(((1<<3)-1)<<29);
    i |= (nf << 29);
    return i;
}

volatile uint64_t* target;
uint8_t test_instruction(uint32_t vsetvli, uint32_t instr) {
    *target = 0xffffffffffffffff;
    evict();
    uint32_t seq[] = {vsetvli, instr};
    struct result r = run_with_instr_seq((uint32_t*)&seq, sizeof(seq)/sizeof(*seq));
    print_diff(&regs, r.regs_result);
    if (r.signum != 0) {
        printf("signum: %d\n", r.signum);
    }
    evict();
    return *((uint8_t*)target);
}

void test_timing(int nf, uint64_t phys) {
    int n = 10000;
    uint64_t sum;

    *target = 0xffffffffffffffff;
    evict();
    sum = 0;
    for (int i = 0; i < n; i++) {
        uint64_t start;
        uint64_t end;
        do {
            switch (nf) {
                case 0:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            ".fill 1, 4, 0x1201f027\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                        break;
                case 1:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            ".fill 1, 4, 0x3201f027\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                        break;
                case 2:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            ".fill 1, 4, 0x5201f027\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                        break;
                case 3:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            ".fill 1, 4, 0x7201f027\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                        break;
                case 4:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            ".fill 1, 4, 0x9201f027\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                        break;
                case 5:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            ".fill 1, 4, 0xb201f027\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                        break;
                case 6:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            ".fill 1, 4, 0xd201f027\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                        break;
                case 7:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            ".fill 1, 4, 0xf201f027\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                    break;
                case -1:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            "vse8.v v0, 0(gp)\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                    break;
                case -2:
                    asm volatile(
                            "vsetvli x0, x0, e16, m1\n\t"
                            "mv gp, %2\n\t"
                            "rdcycle    %0\n\t"
                            ".fill 1, 4, 0x1201f027\n\t"
                            "rdcycle    %1\n\t"
                            : "=r"(start), "=r"(end) : "r"(phys) : "a5", "gp", "t0", "t1");
                        break;
                default:
                    exit(1);
                    break;
            }
        } while (end - start > 100);
        sum += end-start;
    }
    printf("nf=%d\n", nf);
    printf("avg: %ld\n", sum / n);
    evict();
    printf("%lx\n", *target);
}

int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    #ifndef VECTOR
    #error This program needs to be compiled with vector support.
    #endif

    memset(buffer, 0xff, sizeof(buffer));

    target = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE | MAP_POPULATE, -1, 0);

    uint64_t virt = (uint64_t)target;
    uint64_t phys = get_physical_address(virt);

    printf("Virtual address:  %16lx\n", virt);
    printf("Phyiscal address: %16lx\n\n", phys);

    // This one works for every encoding
    uint32_t vsetvli = 0x8807057;
    // This one works only for 128 and 1024 bit
    /* uint32_t vsetvli = 0x0007057; */

    uint32_t instr = 0x10000027; // 128 bit
    /* uint32_t instr = 0x10005027; // 256 bit */
    /* uint32_t instr = 0x10006027; // 512 bit */
    /* uint32_t instr = 0x10007027; // 1024 bit */

    runner_init(1);

    printf("Encoding of src operand (rd) [the values should map]:\n");
    regs.gp.gp = phys;
    for (int i = 0; i <= 31; i++) {
        uint8_t written = test_instruction(vsetvli, set_rs1(set_rd(instr, i), 3));
        printf("rd=%02d: actual=v%02d    (%16lx)\n", i, written, *target);
    }
    regs.gp.gp = 0;
    printf("\n");

    printf("Encoding of dst operand (rs1) [this should print 7 all the time]:\n");
    uint64_t* gp = (uint64_t*)&regs.gp;
    for (int i = 1; i <= 31; i++) {
        gp[i-1] = phys;

        uint8_t written = test_instruction(vsetvli, set_rd(set_rs1(instr, i), 7));
        printf("rs1=%02d: %d            (%16lx)\n", i, written, *target);

        gp[i-1] = 0;
    }
    printf("\n");

    printf("Funct3 [only 128 and 1024 bit work]:\n");
    regs.gp.gp = phys;
    for (int funct3 = 0; funct3 < 1<<3; funct3++) {
        uint8_t written = test_instruction(vsetvli, set_funct3(set_rs1(instr, 3), funct3));
        printf("rs1=%02d: %d            (%16lx)\n", funct3, written, *target);
    }
    printf("\n");

    printf("nf [the values should map]:\n");
    regs.gp.gp = phys;
    for (int i = 0; i < 1<<3; i++) {
        uint8_t written = test_instruction(vsetvli, set_nf(set_rs1(instr, 3), i));
        printf("nf=%d: actual=v%02d    (%16lx)\n", i, written, *target);
    }
    regs.gp.gp = 0;
    printf("\n");

    printf("virt ");
    test_timing(-1, virt);
    printf("non-backed phys ");
    test_timing(-2, 0xa000000000);
    test_timing(0, phys);
    test_timing(1, phys);
    test_timing(2, phys);
    test_timing(3, phys);
    test_timing(4, phys);
    test_timing(5, phys);
    test_timing(6, phys);
    test_timing(7, phys);

    /* printf("xxxxxxxxOther encoding immediate:\n"); */
    /* regs.gp.gp = phys; */
    /* for (int imm = 0; imm < 1<<12; imm++) { */
    /*     for (int i = 0; i <= 31; i++) { */
    /*         /\* for (int funct3 = 0; funct3 < 1<<3; funct3++) { *\/ */
    /*         /\*     uint8_t written = test_instruction(set_funct3(set_xxx(set_rd(instr, i), imm), funct3)); *\/ */
    /*             /\* uint32_t in = set_xxx(set_rd(instr, 1), imm); *\/ */
    /*             uint32_t in = set_xxx(set_rd(instr, i), imm); */
    /*             uint8_t written = test_instruction(in); */
    /*             if (written != 0xf0 && written != 0xff) { */
    /*                 /\* fprintf(stderr, "%x %d\n", imm, written); *\/ */
    /*                 fprintf(stderr, "%x %d\n", in, written); */
    /*                 printf("instr: %x\n", in); */
    /*                 printf("imm: 0x%x\n", imm); */
    /*                 printf("rs1=%02d: %d            (%16lx %lx %lx %lx)\n", imm, written, *target, target[1], target[-1], target[8]); */
    /*                 for (int i=0; i<4096/8; i++) { */
    /*                     if (i != 128 && ((uint64_t*)virt)[i] != 0) { */
    /*                         printf("i: %d\n", i); */
    /*                         exit(1); */
    /*                     } */
    /*                     // last of group */
    /*                     if ((*target | 0xff) != 0xffffffffffffffff) { */
    /*                         exit(1); */
    /*                     } */
    /*                 } */
    /*             } */
    /*         /\* } *\/ */
    /*     } */
    /* } */
    /* printf("\n"); */
}
