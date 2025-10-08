# Fuzzing openC906 & openC910 with Cascade (Section 5.4.2)

This directory provides the artifacts for fuzzing openC906 and openC910 with Cascade.
As the entire setup is complicated and our effort was mainly manual triaging of discovered differences, we do not expect reviewers to reproduce these findings.

> [!IMPORTANT]
> The following steps assume you are running the [Cascade Docker container](https://github.com/comsec-group/cascade-artifacts).

## Initial Setup

In order to run fuzzing campaigns using Cascade we use a slightly modified version of Spike. To build it, do the following:

```sh
cd riscv-isa-sim
mkdir build
cd build
../configure
make -j<n_jobs>
```

## Model compilation

Do the following in order to compile the RTL Verilator models:
```sh
cd c910 # or c906
cd cascade
make clean
make CFLAGS="-std=c++14" prepare_vanilla_notrace # uses run_vanilla_notrace.core
```

## Running Cascade

To run cascade, make sure to first source the environment as in the original repo:
```sh
cd cascade-meta
source env.sh
```

# Notes

Both **c910** and **c906** have their own README with further information.
