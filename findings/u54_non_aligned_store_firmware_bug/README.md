# Compilation

Run make.
This should produce 2 binaries: `assembly_poc` and `compiler_poc`.

# Execution

Execute as `./assembly_poc` or `./compiler_poc`.

Expected output for `assembly_poc`:
```
value at non_aligned_ptr should be 10, is: 10
value at non_aligned_ptr should be  0, is: -1
```

Expected output for `compiler_poc`:
```
non_aligned_struct_member value should be 10, is: 10
non_aligned_struct_member value should be  0, is: 4294967295
```

Note that the non-zero value is non-deterministically either `-1` or `4294967295`.

# Firmware

For archival purposes we provide the vulnerable firmware in `beaglev_fire_vulnerable_firmware.zip`.
Version is:
```
Linux lab48 6.1.33-linux4microchip+fpga-2023.06-20231019+ #1 SMP Thu Oct 19 16:01:29 UTC 2023 riscv64 riscv64 riscv64 GNU/Linux
```
