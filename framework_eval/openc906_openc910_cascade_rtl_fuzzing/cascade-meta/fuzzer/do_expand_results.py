# This script executes the fuzzer on c910 and c906 and measures the performance when we limit ourselves to a certain number of instructions.
# It's purpose is that of adding data to the data from previous results.

# sys.argv[1]: offset for seed (to avoid running the fuzzing on the same instances over again)
# sys.argv[2]: duration of the experiment in core-seconds

from top.fuzzforperfubenchfewerinstructions import fuzz_for_perf_ubench_fewerinstructions
from cascade.toleratebugs import tolerate_bug_for_eval_reduction
from params.fuzzparams import get_max_num_instructions_upperbound
from common.spike import calibrate_spikespeed
from common.profiledesign import profile_get_medeleg_mask

import json
import os
import sys
from collections import defaultdict

def load_existing_data(filename):
    """Load existing data from the JSON file if it exists, otherwise return a default structure."""
    if os.path.exists(filename):
        with open(filename, 'r') as f:
            try:
                return json.load(f)
            except json.JSONDecodeError:
                print("Warning: existing JSON file is corrupted or empty. Starting fresh.")
                return {}
    else:
        return {}

def save_data(filename, data):
    """Save data to the JSON file."""
    with open(filename, 'w') as f:
        json.dump(data, f)

def initialize_missing_designs(data, design_names, nums_instructions):
    """Ensure that each design and number of instructions has an initialized structure."""
    for design_name in design_names:
        if design_name not in data['instance_gen_durations']:
            data['instance_gen_durations'][design_name] = {}
            data['run_durations'][design_name] = {}
            data['effective_num_instructions'][design_name] = {}
        for num_instructions in nums_instructions:
            num_instr_str = str(num_instructions)
            if num_instr_str not in data['instance_gen_durations'][design_name]:
                data['instance_gen_durations'][design_name][num_instr_str] = []
                data['run_durations'][design_name][num_instr_str] = []
                data['effective_num_instructions'][design_name][num_instr_str] = []

def single_measurement(design: str, num_instructions: int, time_limit_seconds: int, seed_offset: int):
    authorize_privileges = True
    instance_gen_durations, run_durations, effective_num_instructions = fuzz_for_perf_ubench_fewerinstructions(design, num_instructions*1234567 + seed_offset, authorize_privileges, time_limit_seconds, num_instructions)
    return instance_gen_durations, run_durations, effective_num_instructions

if __name__ == '__main__':
    import multiprocessing as mp

    if "CASCADE_ENV_SOURCED" not in os.environ:
        raise Exception("The Cascade environment must be sourced prior to running the Python recipes.")

    if len(sys.argv) != 4:
        raise Exception("Usage: python3 do_performance_ubenchmark_fewinstructions.py <seed_offset> <time_limit_seconds_per_core> <num_workers>")

    seed_offset = int(sys.argv[1])
    time_limit_seconds_per_core = int(sys.argv[2])
    num_workers = int(sys.argv[3])

    design_names = [
        'openc906-cascade',
        'openc910-cascade',
    ]
    nums_instructions = [1, 10, 100, 1000, 10000, 100000]
    calibrate_spikespeed('openc906-cascade')

    # Load existing data if it exists
    filename = 'perf_ubenchmark_fewinstructions.json'
    existing_data = load_existing_data(filename)

    if existing_data:
        data = existing_data
    else:
        data = {
            'nums_instructions': nums_instructions,
            'instance_gen_durations': {},
            'run_durations': {},
            'effective_num_instructions': {}
        }

    initialize_missing_designs(data, design_names, nums_instructions)

    for design_name in design_names:
        profile_get_medeleg_mask(design_name)
        for num_instructions in nums_instructions:
            print(f"Starting fuzzing for micro-benchmark of programs with {num_instructions} instructions on `{design_name}`.")

            input_pool = [(design_name, num_instructions, time_limit_seconds_per_core, seed_offset + 1000 * i) for i in range(num_workers)]
            seed_offset += 1000000 * num_workers
            with mp.Pool(processes=num_workers) as pool:
                results = pool.starmap(single_measurement, input_pool)

            # Append new results to the existing data structure
            num_instr_str = str(num_instructions)
            for worker_result in results:
                new_instance_gen_durations, new_run_durations, new_effective_num_instructions = worker_result
                data['instance_gen_durations'][design_name][num_instr_str] += new_instance_gen_durations
                data['run_durations'][design_name][num_instr_str] += new_run_durations
                data['effective_num_instructions'][design_name][num_instr_str] += new_effective_num_instructions
    save_data(filename, data)
    print(f"Appended results to {filename}")

else:
    raise Exception("This module must be at the toplevel.")

