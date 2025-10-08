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
Running ...
 ...execute EndOfCompile callbacks
 ...propagate initialization events
 ...execute StartOfSim callbacks
 ...run scheduler
	********* Init Program *********
	********* Wipe memory to 0 *********
	********* Read program *********
WARNING: ../logical/tb/tb.v:128: $readmemh: Standard inconsistency, following 1364-2005.
WARNING: ../logical/tb/tb.v:129: $readmemh: Standard inconsistency, following 1364-2005.
WARNING: ../logical/tb/tb.v:129: $readmemh(data.pat): Not enough words in the file for the requested range [0:65535].
	********* Load program to memory *********
*************************************************************
* Error: There is no instructions retired in the last        2000 cycles! *
*              Simulation Fail and Finished!                *
*************************************************************
 ...execute Postsim callbacks
 ... 225.166 seconds, 777488.0/769408.0/5496.0 KBytes size/rss/shared
Event counts:
        8047 time steps (pool=113)
     2623427 thread schedule events
     7819293 assign events
             ...assign(vec4) pool=308946
             ...assign(vec8) pool=204
             ...assign(real) pool=256
             ...assign(word) pool=256
             ...assign(word/r) pool=204
     1865151 other events (pool=73728)
```
The simulation ends with a timeout after around 5 minutes, indicating that the core hangs.
