# C910 Virtual Address Zero CPU Halt

On T-Head XuanTie C910, loading from virtual address zero halts the CPU.
Non-vulnerable CPUs just execute the load.

## Building

Build the PoC with:
``` sh
make
```

### Running

Warning: the PoC halts the machine, a hard reset is required afterwards.

Run the PoC with:
``` sh
sudo ./vaddr_zero_cpu_halt
```

Expected output:
```
WARNING: Are you sure that you want to halt the CPU? The machine requires a hard reset afterwards. Press ENTER to continue.

Running the PoC... On vulnerable machines this should be the last thing you see. On non-vulnerable machines this will terminate in 1s.
```
