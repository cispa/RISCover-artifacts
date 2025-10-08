# Core Utilization & Framework Overhead (Section 5.1.1, Figure 4)

This file describes how to measure the network and sequence generation overhead of RISCover (Figure 4).
The experiments and commands all need to be run in the [framework root](../../RISCover_framework/).

First, apply the benchmarking patch:
```sh
patch -p1 -F10 < misc/profiling.patch
```

## On-Server Generation

Start the server:
```sh
python server/diffuzz-server.py --floats --generator RandomDiffFuzzGenerator --seq-len 3
```

Compile the client:
```sh
build-client --build-flags "-DMAX_SEQ_LEN=3 -DWITH_REGS -DCOMPRESS_RECV -DFLOATS" --target diffuzz-client --out diffuzz-client
```

Copy to the clients you want to connect and run as:
```sh
./diffuzz-client <server-ip> <server-port>
```

Once all clients are connected, hit ENTER to start the fuzzing.
The clients log the benchmarks to stdout.
The benchmark can be stopped after running for around 1 minute.

Expected output when running on C908 (with a powerful enough second CPU, e.g., 2xU74):
```
=== Profiling Totals ===
User time:   92.78 seconds (50.59%)
Kernel time: 90.60 seconds (49.41%)

Total time: 188.86s
generation: 1.90s (1.01%)
running: 157.79s (83.55%)
  of which actual running: 69.21s (36.65%)
net-pack: 3.18s (1.68%)
net-send: 21.74s (11.51%)
net-recv: 4.25s (2.25%)
```
When benchmarking on different CPUs, the outputs will differ.
Expect difference of up to +-5% even when running with the same configuration.

The results show that on-server generation has a low network overhead of around 7% (`(1.68+11.51+2.25)*0.5`).
General overhead is also low, with around 40% spent running inputs (`83.55*0.5`).

## On-Client Generation

> [!IMPORTANT]
> For the offline sequence generation, a server that can execute RISC-V binaries is needed.
> binfmt is a good option for non-RISC-V machines.

Start the server:
```sh
python server/diffuzz-server.py --floats --generator OfflineRandomDiffFuzzGenerator --seq-len 3
```

Compile the client:
```sh
build-client --build-flags "-DWITH_REGS -DMAX_SEQ_LEN=3 -DJUST_SEQ_NUM -DFLOATS" --target diffuzz-client --out diffuzz-client
```

Copy to the clients you want to connect and run as:
```sh
./diffuzz-client <server-ip> <server-port>
```

Once all clients are connected, hit ENTER to start the fuzzing.
The clients log the benchmarks to stdout.
The benchmark can be stopped after running for around 1 minute.

Expected output when running on C908 (with a powerful enough second CPU, e.g., 2xU74):
```
=== Profiling Totals ===
User time:   2953.40 seconds (59.36%)
Kernel time: 2021.67 seconds (40.64%)

Total time: 5227.38s
generation: 958.26s (18.33%)
running: 3621.68s (69.28%)
  of which actual running: 1570.11s (30.04%)
net-pack: 77.27s (1.48%)
net-send: 564.37s (10.80%)
net-recv: 5.80s (0.11%)
```
When benchmarking on different CPUs, the outputs will differ.
Expect difference of up to +-5% even when running with the same configuration.

The results show that on-device sequence generation does not decrease overhead.
Still, around 40% is spent running inputs (`69.28*0.6`).
