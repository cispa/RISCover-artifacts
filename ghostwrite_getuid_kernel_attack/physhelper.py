#!/usr/bin/env python3
# Privileged helper tool to resolve physical addresses of kernel symbols.
# Used to resolve the address of sys_getuid and to read the functions original content using the reader.
import subprocess
import os

def resolve_symbol(name):
    for line in open("/proc/kallsyms"):
        if name in line:
            if line.split()[2] == name:
                return int(line.split()[0], 16)
            print(line.split())
    raise Exception(f"symbol {name} not found")

def find_kernel_base():
    for line in open("/proc/iomem"):
        if "Kernel image" in line:
            return int(line.split("-")[0].strip(), 16)
    raise Exception("kernel base not found :(")
    
KERNEL_PHYS_BASE = find_kernel_base()
# offset for some reason
KERNEL_PHYS_BASE += 0x2000

KERNEL_VIRT_BASE = resolve_symbol("__init_begin")

def read_code(symbol, offset, size):
    global KERNEL_VIRT_BASE, KERNEL_PHYS_BASE
    symbol_kern_addr = resolve_symbol(symbol)
    subprocess.check_output(["./reader", f"0x{symbol_kern_addr - KERNEL_VIRT_BASE + KERNEL_PHYS_BASE + offset:x}", f"0x{size:x}", "out.bin"])
    return open("out.bin", "rb").read()[:size]

def disassemble_symbol(name, size):
    global KERNEL_VIRT_BASE, KERNEL_PHYS_BASE
    symbol_kern_addr = resolve_symbol(name)
    subprocess.check_output(["./reader", f"0x{symbol_kern_addr - KERNEL_VIRT_BASE + KERNEL_PHYS_BASE:x}", f"0x{size:x}", "out.bin"])
    os.system(f"objdump -b binary --adjust-vma=0x{symbol_kern_addr:x} -m riscv -D out.bin")

if not KERNEL_VIRT_BASE:
    raise Exception("please run me as root")

if __name__ == "__main__":
    with open("phys_data.py", "w") as f:
        f.write(f"get_uid_code = {repr(read_code('sys_getuid', 0, 14))}\n")
        f.write(f"get_uid_addr = {hex(resolve_symbol('sys_getuid') - KERNEL_VIRT_BASE + KERNEL_PHYS_BASE)}\n")
