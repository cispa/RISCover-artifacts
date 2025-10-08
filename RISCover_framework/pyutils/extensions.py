#!/usr/bin/env python3
import os
cmd=f"make -C {os.path.join(os.path.dirname(__file__), 'riscv_opcodes')} EXTENSIONS='rv* unratified/rv* undoc/*'"
print(cmd)
os.system(cmd)
