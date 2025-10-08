#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "module/sample.h"

int main() {
    int ret;
    int fd = open(MODULE_DEVICE_PATH, O_RDONLY);
    /* ret = ioctl(fd, MODULE_IOCTL_CMD_VEC_ENABLE, 0); */

    /* ret = ioctl(fd, MODULE_IOCTL_CMD_VEC_DISABLE, 0); */

    /* evict(); */
    /* asm volatile( */
    /*         "vsetvli x0, x0, e16, m1\n\t" */
    /*         "vmv.v.x v8, %1\n\t" */
    /*         "mv gp, %0\n\t" */
    /*         /\* vse1024.v v1, 0(gp) *\/ */
    /*         ".fill 1, 4, 0xf201f0a7\n\t" */
    /*         "fence" :: "r"(phys), "r"(0xfe) : "a5", "gp"); */

    /* printf("Value after:      %16lx\n", *target); */

    /* printf("Testing with vector enabled. This should work\n"); */
    /* *target = 0xaa; */
    /* printf("Value before:     %16lx\n", *target); */

    printf("now trying\n");
    printf("%f\n", 1.0/3);
    ret = ioctl(fd, MODULE_IOCTL_CMD_FLOAT_DISABLE, NULL);
    printf("after\n");
    printf("%f\n", 1.0/4);

    /* printf("Value after:      %16lx\n", *target); */

    /* printf("Testing with vector disabled. This should sigill at instruction 0xf201f0a7.\n"); */
    /* *target = 0xaa; */
    /* printf("Value before:     %16lx\n", *target); */
    /* i.vec_enable = 0; */
    /* ret = ioctl(fd, MODULE_IOCTL_CMD_VEC_TEST, &i); */
    /* printf("Value after:      %16lx\n", *target); */
}
