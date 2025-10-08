# C908 Illegal Vector Instruction Halt

On T-Head XuanTie C908, executing an illegally-encoded vector instruction halts the CPU.
Non-vulnerable CPUs SIGILL.

## Building

Build the PoC with:
``` sh
make
```

### Running

Warning: the PoC halts the machine, a hard reset is required afterwards.

Run the PoC with:
``` sh
./c908_halt
```

Expected output:
```
WARNING: Are you sure that you want to halt the CPU? The machine requires a hard reset afterwards. Press ENTER to continue.

Running the PoC... On vulnerable machines this should be the last thing you see. On non-vulnerable machines this will SIGILL.
```
