#!/usr/bin/env python3
import os
import sys
FRAMEWORK_ROOT = os.getenv("FRAMEWORK_ROOT")
if not FRAMEWORK_ROOT:
    print("Set FRAMEWORK_ROOT to root dir of framework")
    exit(1)
sys.path.append(FRAMEWORK_ROOT)

from pyutils.shared_logic import parse_and_set_flags, parse_flags
parse_and_set_flags()

import pyutils.config as config

from pyutils.inp import InputWithValuesRiscv64
from pyutils.shared_logic import parser_add_common_extension_parsing, get_collection_from_args, get_most_common_argparser
from pyutils.util import bcolors, color_str, gp, fp
from pyutils.riscv.riscv_instruction_collection import RiscvInstructionCollection
from pyutils.generation.generators.randomdifffuzzgenerator import RandomDiffFuzzGenerator
from pyutils.riscv.riscv_instruction_collection import RiscvInstructionCollection

from filters import all_filters, aliases, get_aliases, never_found
from multiprocessing import Pool
from time import time
import sys
import json
import numpy as np
import argparse

parser = argparse.ArgumentParser()
parser.add_argument("workload", help="One of: cascade, gw, c906_hang")
parser.add_argument("--weighted", action="store_true", help="Weighted results")
preargs, _ = parser.parse_known_args()

workload = preargs.workload
weighted = preargs.weighted

config.FLOATS = True

match workload:
    case "cascade":
        bugs = [
            "v1", "v2", "v3", "v4", "v5", "v6", "v7", "v8", "v9", "v14",
            "p6",
            "k1", "k5",
            "c1", "c2", "c3", "c4", "c5", "c6", "c7", "c10",
            "b1"
        ]
        add_extensions = []
    case "c906_hang":
        bugs = [workload]
        add_extensions = ["custom/rv_thead"]
    case "gw":
        config.VECTOR = True
        bugs = [workload]
        add_extensions = ["custom/rv_thead"]

parser = get_most_common_argparser()
parser.add_argument("workload", help="One of: cascade, gw, c906_hang")
parser.add_argument("--weighted", action="store_true", help="Weighted results")
parser_add_common_extension_parsing(parser)
args = parser.parse_args()
args.add_extensions = add_extensions
collection = get_collection_from_args(args)

print("Starting")

seq_len = 3
num_regs = 5
from seeds import SEEDS
# SEEDS = SEEDS[:10]
# SEEDS = [86378258, 4257838780]

# n inputs per client in each step
# We gradually increase as some bugs are found quite early
n_start = 10000
n_end = 100000

# TODO: use same code here for excluding instructions
# for example csrr shouldnt be in

def number_range_to_chunks_of(n, chunk_size):
    chunk_count = n // chunk_size
    remainder = n % chunk_size
    if remainder > 0:
        return [chunk_size]*chunk_count+[remainder]
    else:
        return [chunk_size]*chunk_count

def process_inputs(args):
    generator, counter, n, active_filters = args

    # Size of batches in which to work
    # dont increase too much as this increases ram usage
    batch_size = 50000
    local_completed_filters = dict()

    for nn in number_range_to_chunks_of(n, batch_size):
        for k, inp in enumerate(generator.generate(counter=counter, n=nn)):
            inp = inp.to_input_with_values()
            inp.fill_verbose(collection)

            rm_filters = set()
            for name in active_filters:
                if name not in local_completed_filters:
                    if all_filters[name](inp):
                        local_completed_filters[name]=counter+k

        counter += nn

    return local_completed_filters

# For correct tracebacks in pooled code
from tblib import pickling_support
pickling_support.install()

pool = Pool()
nprocesses = pool._processes

inputs_to_bug_per_seed = []
for seedi, seed in enumerate(SEEDS):
    start = time()
    counter = 0

    generator = RandomDiffFuzzGenerator(instruction_collection=collection, seq_len=seq_len, num_regs=num_regs, seed=seed, weighted=weighted)

    print("Seed", seedi, seed)

    active_filters = set(bugs)
    completed_filters = dict()

    n = n_start
    while True:
        chunks = []
        for _ in range(nprocesses):
            chunks += [(generator, counter, n, active_filters)]
            counter += n

        results = pool.map(process_inputs, chunks)

        # print(results)
        # print(f"Found {name} at {j+k}:", list(str(i) for i in inp.instructions))

        newly_found = dict()
        for found in results:
            for name, j in found.items():
                if name in newly_found:
                    newly_found[name] = min(newly_found[name], j)
                else:
                    newly_found[name] = j

        for new_name, name in aliases.items():
            if name in newly_found:
                newly_found[new_name] = newly_found[name]

        for name, j in sorted(newly_found.items(), key=lambda item: item[1]):
            sys.stdout.write("\033[K")
            print(f"Found {name} at {j}")
            if name in active_filters:
                active_filters.remove(name)
            completed_filters[name] = j

        if newly_found:
            sys.stdout.write("\033[K")
            print("Not found yet:", ", ".join(list(active_filters)+get_aliases(active_filters)+never_found))
        if len(active_filters) == 0:
            inputs_to_bug_per_seed += [completed_filters]
            break

        print(f"Counter: {counter}, Inputs/s: {counter/(time()-start)}", end='\r', flush=True)

        if n < n_end:
            n += 10000

pool.close()
pool.join()

mean_inputs_to_bug = {}
for bug in bugs:
    values = [completed[bug] for completed in inputs_to_bug_per_seed]
    mean_inputs_to_bug[bug] = np.mean(values)

with open(f"results_{workload}{'_weighted' if weighted else ''}.json", "w") as f:
    # f.write(json.dumps(mean_inputs_to_bug | {b: -1  for b in not_found}))
    f.write(json.dumps(mean_inputs_to_bug))
