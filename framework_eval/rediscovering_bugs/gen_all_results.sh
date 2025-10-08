#!/usr/bin/env bash
set -e

workloads=(gw cascade c906_hang)
for workload in "${workloads[@]}"; do
    echo "$workload, unweighted"
    python3 eval_parallelize_inputs.py "$workload"
    json_files+=("results_${workload}.json")
    echo "$workload, weighted"
    python3 eval_parallelize_inputs.py --weighted "$workload"
    weighted_json_files+=("results_${workload}_weighted.json")
done

jq -s 'add' "${json_files[@]}" > results_sequence_gen_eval.json
jq -s 'add' "${weighted_json_files[@]}" > results_sequence_gen_eval_weighted.json

echo "Results in:"
echo results_sequence_gen_eval.json
echo results_sequence_gen_eval_weighted.json
