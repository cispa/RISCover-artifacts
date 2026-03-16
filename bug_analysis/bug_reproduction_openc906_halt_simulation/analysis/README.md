# Minimal PoC Analysis Framework

This assumes you already compiled the core.

To compile `main.c` run:
```sh
make
```

To run the program in the compiled core, run:
```sh
make run
```

To look at the disassembly:
```
make dump
```

Expected output when running the initial program:
```
	********* Init Program *********
	********* Wipe memory to 0 *********
	********* Read program *********
	********* Load program to memory *********
*************************************************************
* Error: There is no instructions retired in the last        2000 cycles! *
*              Simulation Fail and Finished!                *
*************************************************************
```
The simulation ends with a timeout, indicating that the core hangs.
