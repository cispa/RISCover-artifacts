import os
import json
import sys
import subprocess
import re
import tempfile
import shutil
from collections import Counter
import matplotlib.pyplot as plt
from concurrent.futures import ProcessPoolExecutor, as_completed
from functools import partial

binaries = 0

from pyutils.riscv.riscv_instruction_collection import RiscvInstructionCollection
extensions = RiscvInstructionCollection.get_extensions_matching_globs(["rv*"])
collection = RiscvInstructionCollection(extensions)

def extract_deb_files(deb_file, extract_to):
    try:
        subprocess.run(["dpkg-deb", "-x", deb_file, extract_to], check=True)
    except subprocess.CalledProcessError:
        print(f"Failed to extract {deb_file}")

def disassemble_binary(binary_path):
    # shutil.copyfile(binary_path, "/tmp/binary")
    try:
        with tempfile.NamedTemporaryFile() as tmpfile:
            subprocess.run(["riscv64-unknown-linux-gnu-objcopy", "--dump-section", f".text={tmpfile.name}", binary_path], check=True)
            text = tmpfile.read()
        opcodes = collection.disassemble_bytes(text)
        global binaries
        binaries += 1
        return opcodes
    except subprocess.CalledProcessError:
        print(f"Failed to disassemble {binary_path}")
        return []

def process_deb_file(deb_file):
    opcode_counter = Counter()
    with tempfile.TemporaryDirectory() as tmpdir:
        extract_deb_files(deb_file, tmpdir)

        for root, _, files in os.walk(tmpdir):
            for file in files:
                file_path = os.path.join(root, file)
                if os.access(file_path, os.X_OK):  # Check if file is executable
                    opcodes = disassemble_binary(file_path)
                    opcode_counter.update(opcodes)
    return opcode_counter

def plot_histogram(opcode_counter):
    opcodes, counts = zip(*opcode_counter.most_common(20))  # Top 20 most common opcodes
    with open("opcodes.json", "w") as f:
        f.write(json.dumps(opcode_counter))
    print(opcode_counter.most_common(20))
    plt.figure(figsize=(10, 6))
    plt.bar(opcodes, counts)
    plt.xlabel('Opcode')
    plt.ylabel('Frequency')
    plt.title('Histogram of Opcode Frequency')
    plt.xticks(rotation=90)
    plt.tight_layout()
    plt.show()

def main(directory):
    global binaries
    opcode_counter = Counter()

    deb_files = []
    for root, _, files in os.walk(directory):
        for file in files:
            if file.endswith(".deb"):
                deb_files.append(os.path.join(root, file))

    with ProcessPoolExecutor(max_workers=16) as executor:
        futures = [executor.submit(process_deb_file, deb_file) for deb_file in deb_files]
        for future in as_completed(futures):
            result = future.result()
            opcode_counter.update(result)
            binaries += sum(result.values())

    print(f"Processed {binaries} binaries")
    plot_histogram(opcode_counter)

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("Usage: python script.py <directory>")
        sys.exit(1)

    main(sys.argv[1])

