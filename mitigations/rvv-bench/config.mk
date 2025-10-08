
WARN=-Wall -Wextra -Wno-unused-function -Wno-unused-parameter

# freestanding using any recent clang build
# CC=clang
# CFLAGS=--target=riscv64 -march=rv64gcv_zba_zbb_zbs -O3 ${WARN} -nostdlib -fno-builtin -ffreestanding
#CFLAGS=--target=riscv32 -march=rv32gc_zve32f_zba_zbb_zbs -O3 ${WARN} -nostdlib -fno-builtin -ffreestanding

ifndef CPU
  $(error CPU is not set. Example: make CPU=C910)
endif

CFLAGS=-O3 ${WARN} -DCPU=$(CPU)
ifeq ($(CPU),X60)
# NOTE: somehow needed on our X60 machine, c99 (default) does not work
CC = cc
CFLAGS += -DENABLE_RDCYCLE_HACK
endif
ifeq ($(CPU),C910)
CFLAGS += -march=rv64gcv0p7 -static
ifneq ($(TOOL_EXTENSION),)
CC = $(TOOL_EXTENSION)/riscv64-unknown-elf-gcc
endif
else
CFLAGS += -march=rv64gcv
endif
