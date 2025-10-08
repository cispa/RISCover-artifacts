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
n_start = 100
n_end = 50000

# TODO: use same code here for excluding instructions
# for example csrr shouldnt be in

# https://stackoverflow.com/a/54802737
def chunks(l, n):
    for i in range(0, n):
        yield l[i::n]

def process_seeds(args):
    seeds = args

    results = []
    for seedi, seed in enumerate(seeds):
        print(seedi, seed)

        generator = RandomDiffFuzzGenerator(instruction_collection=collection, seq_len=seq_len, num_regs=num_regs, seed=seed, weighted=weighted)

        batch_size = n_start
        completed_filters = dict()

        counter = 0
        while True:
            for k, inp in enumerate(generator.generate(counter=counter, n=batch_size)):
                inp = inp.to_input_with_values()
                inp.fill_verbose(collection)

                for name in bugs:
                    if name not in completed_filters:
                        if all_filters[name](inp):
                            completed_filters[name]=counter+k

            counter += batch_size
            if batch_size < n_end:
                batch_size *= 2

            if len(bugs) == len(completed_filters):
                break

        results += [completed_filters]

    return results

# For correct tracebacks in pooled code
from tblib import pickling_support
pickling_support.install()

pool = Pool()
nprocesses = pool._processes

results = [x for results in pool.map(process_seeds, chunks(SEEDS, nprocesses)) for x in results]

pool.close()
pool.join()

mean_inputs_to_bug = {}
mean_instructions_to_bug = {}
for bug in bugs:
    values = [completed[bug] for completed in results]
    mean_inputs_to_bug[bug] = np.mean(values)
    mean_instructions_to_bug[bug] = np.mean([(value + 1) * seq_len for value in values])

print(mean_inputs_to_bug)
print("NOTE: this is the number of instructions, not num of inputs:")
print(mean_instructions_to_bug)

with open(f"results_{workload}{'_weighted' if weighted else ''}.json", "w") as f:
    # f.write(json.dumps(mean_inputs_to_bug | {b: -1  for b in not_found}))
    f.write(json.dumps(mean_instructions_to_bug))
