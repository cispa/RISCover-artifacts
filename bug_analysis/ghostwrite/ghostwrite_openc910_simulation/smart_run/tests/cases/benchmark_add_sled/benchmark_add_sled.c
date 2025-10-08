#include "stdio.h"

int main (void)
{
  printf("starting sled\n");
  unsigned long sum;
  asm volatile (
      "li x5, 0\n"                  // Clear accumulator
      "li x6, 100\n"                // Outer loop counter
      "1:\n"                        // Outer loop label
      ".rept 10000\n"
      "addi x5, x5, 1\n"
      ".endr\n"
      "addi x6, x6, -1\n"           // Decrement outer counter
      "bnez x6, 1b\n"               // Loop until x6 == 0
      "mv %0, x5\n"                 // Output result to C
      : "=r"(sum)
      :
      : "x5", "x6"                  // Clobbered registers
  );
  printf("end %lu\n", sum);

  return 0;
}

/*
Results:
i9-12900K

make runcase CASE=hello_world SIM=verilator REBUILD=yes GCC_THREADS=`nproc` VERILATOR_THREADS=8 && time make runcase SIM=verilator CASE=benchmark_add_sled
8 threads
make runcase SIM=verilator CASE=benchmark_add_sled  1139,19s user 0,12s system 796% cpu 2:23,11 total
"li x6, 100\n"                // Outer loop counter
"1:\n"                        // Outer loop label
".rept 10000\n"
1000000/143.11=6988 (7k)

make runcase CASE=hello_world SIM=verilator REBUILD=yes GCC_THREADS=`nproc` VERILATOR_THREADS=16 && time make runcase SIM=verilator CASE=benchmark_add_sled
16 threads
make runcase SIM=verilator CASE=benchmark_add_sled  2941,39s user 0,11s system 1593% cpu 3:04,60 total
"li x6, 100\n"                // Outer loop counter
"1:\n"                        // Outer loop label
".rept 10000\n"
1000000/180=5.5k

make runcase CASE=hello_world SIM=verilator REBUILD=yes GCC_THREADS=`nproc` VERILATOR_THREADS=4 && time make runcase SIM=verilator CASE=benchmark_add_sled
4 threads
make runcase SIM=verilator CASE=benchmark_add_sled  124,25s user 0,11s system 392% cpu 31,689 total
"li x6, 10\n"                // Outer loop counter
"1:\n"                        // Outer loop label
".rept 10000\n"
100000/31.689=3k

make runcase CASE=hello_world SIM=verilator REBUILD=yes GCC_THREADS=`nproc` VERILATOR_THREADS=1 && time make runcase SIM=verilator CASE=benchmark_add_sled
1 thread
"li x6, 10\n"                // Outer loop counter
"1:\n"                        // Outer loop label
".rept 10000\n"
make runcase SIM=verilator CASE=benchmark_add_sled  80,55s user 0,12s system 99% cpu 1:20,68 total
100000/80.68=1239

C910 hardware
"li x6, 1000000\n"                // Outer loop counter
"1:\n"                        // Outer loop label
".rept 10000\n"
10000000000
./a.out  13.49s user 0.00s system 99% cpu 13.605 total
10000000000/14=735023888
*/
