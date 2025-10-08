#!/usr/bin/env python3
import os
import yaml
import csv
from pyutils.config import FRAMEWORK_ROOT
from pyutils.instruction_collection import InstructionCollection
from pyutils.immediate import SignedImmediate, UnsignedImmediate
import random
import glob
import json

# TODO: non twos
# TODO: also do this for regs, probably add super class with get_random_mask
immediates = {
    "imm12": UnsignedImmediate([(31,20)]),
    "imm12hi": UnsignedImmediate([(31, 25), (11, 7)])
}

class RiscvInstructionCollection(InstructionCollection):
    opcodes_dir = os.path.join(os.path.dirname(__file__), 'riscv_opcodes')

                                   # relative to FRAMEWORK_ROOT
    def __init__(self, extensions, weights_file="pyutils/riscv/weighted_opcodes.json", remove_instructions=[]):
        self.weights_file = weights_file
        self.removed_instructions = set()

        assert("*" not in x for x in extensions)
        # TODO: not sure why we can't make clean instr_dict.yaml here
        # when make instr_dict.yaml is used, rdcycle is not included, only when everything is build
        cmd = f"make -C {self.opcodes_dir} clean everything EXTENSIONS='{' '.join(extensions)}'"
        if os.system(f"{cmd} >/dev/null 2>&1") != 0:
            raise Exception(f"Couldn't init {', '.join(extensions)} with cmd:\n{cmd}")

        with open(os.path.join(os.path.dirname(__file__), 'riscv_opcodes/instr_dict.yaml'), 'r') as outfile:
            insns = {key.replace('_', '.'): value for key, value in yaml.safe_load(outfile).items()}
            for k in insns:
                insns[k]["variable_fields"] = [i.replace('_', '.') for i in insns[k]["variable_fields"]]

        # insns["unimp"] = {
        #     "encoding": "----------------0000000000000000",
        #     "extension": ["rv_unimp"],
        #     "mask": "0xffff",
        #     "match": "0",
        #     "variable_fields": []
        # };

        if len(insns) == 0:
            print("No instructions generated from the specified extensions. Make sure they exist or match the glob you specified.")
            print(f"You used {', '.join(extensions)}")
            print(f"The command is {cmd}")
            exit(1)

        self.extensions = extensions

        # Remove instructions from dict
        for i in remove_instructions:
            if i in insns:
                del insns[i]
                removed_instructions.add(i)

        assert(insns)

        arg_lut = {}
        with open(os.path.join(os.path.dirname(__file__), 'riscv_opcodes/arg_lut.csv'), 'r') as f:
            csv_reader = csv.reader(f, skipinitialspace=True)
            for row in csv_reader:
                k = row[0].replace("_", ".")
                v = (int(row[1]), int(row[2]))
                arg_lut[k] = v

            # TODO: these are not automatically parsed for some reason
            arg_lut['mop.r.t.30'] = (30,30)
            arg_lut['mop.r.t.27.26'] = (27,26)
            arg_lut['mop.r.t.21.20'] = (21, 20)
            arg_lut['mop.rr.t.30'] = (30,30)
            arg_lut['mop.rr.t.27.26'] = (27, 26)
            arg_lut['c.mop.t'] = (10,8)

        # E.g. '101011010111-----000-----1110111'
        # result: [(0, '1110111'), (12, '000'), ...]
        def split_encoding_str(encoding):
            encodings = []
            current = ""
            current_start = 0
            for i, e in enumerate(reversed(encoding)):
                if e == '-':
                    if current:
                        encodings += [(current_start, current)]
                        current = ""
                else:
                    if current:
                        current = e + current
                    else:
                        current_start = i
                        current = e

            if current:
                encodings += [(current_start, current)]

            return encodings

        self.instructions = {}
        for mnemonic, values in insns.items():
            assert(mnemonic not in self.instructions)

            self.instructions[mnemonic] = {
                "mnemonic": mnemonic,
                "extension": values["extension"],
                # NOTE: we don't use a dict here since some fields may not have a name
                "fields": []
            }

            for start, encoding in split_encoding_str(values["encoding"]):
                value = int(encoding, 2)
                mask = (1<<len(encoding))-1
                self.instructions[mnemonic]["fields"].append({
                    "range": (len(encoding)+start-1, start),
                    "name": None,
                    "value": value,
                    "mask": mask
                })

            value = int(values["match"], 16)
            mask = int(values["mask"], 16)
            combined_mask = self.gen_combined_mask(self.instructions[mnemonic])
            assert(combined_mask == (mask, value))

            for field in values["variable_fields"]:
                msb, lsb = arg_lut[field]
                self.instructions[mnemonic]["fields"].append({
                    # MSB and LSB index
                    "range": (msb, lsb),
                    "name": field,
                    # 0 says everything can be set for these bits
                    "value": 0,
                    "mask": 0
                })

            combined_mask = self.gen_combined_mask(self.instructions[mnemonic])
            self.instructions[mnemonic]["combined_mask"] = combined_mask

        with open(os.path.join(FRAMEWORK_ROOT, self.weights_file), "r") as f:
            self.weights = json.load(f)

        self.update_maps()

    def to_dict(self):
        d = super().to_dict()
        d["type"] = "RiscvInstructionCollection"
        d["weights_file"] = self.weights_file
        return d

    def randomly_init_instr(self, mnemonic, num_regs):
        instr = self.init_instr(mnemonic=mnemonic)

        insn = self.instructions[mnemonic]

        mask, value = insn["combined_mask"]
        b = instr.value

        # TODO: maybe store a list of variable fields
        # TODO TODO: yes do this, and then use it below in the assert(any...
        # make it an dict and improve extract_field_value above
        for var in insn["fields"]:

            range_end, range_start = var["range"]
            mask = var["mask"]
            name = var["name"]

            # TODO: best case we would use this mask, but riscv has no weird fields where only some bits are set
            # therefore it doesnt make a difference
            # inverted_mask = (~mask & ((1<<(range_end-range_start))-1)) << range_start
            if not name:
                continue

            msb, lsb = (range_end, range_start)

            # TODO: just skip fences for now (above)
            # check which fields get which values later
            # if (i == "fence_tso" or i == "fence") and (var == "rs1" or var == "rd"):
            #     # They should both be 0
            #     continue

            # TODO: provide interesting values here
            # and if we provide triple, use the same regs
            if name.replace("lo", "hi") in immediates:
                if name.endswith("lo"):
                    # print(name, insn["nameiable_fields"])
                    # TODO: weird, for c_nzuimm6lo this assertion fails
                    assert(any(map(lambda n: name.replace("lo", "hi") == n["name"], insn["fields"])))
                    continue
                v = immediates[name].get_random()
                b |= immediates[name].bit_mask(v)
            elif any([r in name for r in ["rd", "rs", "fd", "fs", "vd", "vs"]]):
                bits = msb-lsb+1
                assert(bits == 5 or bits == 3)
                if insn["mnemonic"] == "csrrs" and name == "rd":
                    v = 0
                else:
                    # TODO: do something smart here for compressed instructions
                    # In 1 out of num_regs+1 cases provide random register
                    if random.randint(0, num_regs) == 0:
                        v = random.randint(0, (1<<bits)-1)
                    else:
                        v = random.randint(0, min(num_regs-1, (1<<bits)-1))
                b |= v<<lsb
            # elif name == "csr":
            #     # only allow floating point operations
            #     # other csrs ruin the differential fuzzing
            #     v = 0x003
            #     b |= v<<lsb
            else:
                bits = msb-lsb+1
                v = random.getrandbits(bits)
                b |= v<<lsb
            # if verbose:
            #     print(f"{var}=0x{v:x}")

        if b & 0x3 != 0x3:
            b |= 0x0001 << 16
        # if verbose:
        #     print(insn["mnemonic"], hex(b))

        instr.value = b

        return instr

    # TODO: maybe return disassembledinsrtuction with disassemble?
    def extract_field_value(self, instr, d_instr, field):
        return self.extract_value(instr, *next(filter(lambda f: f["name"] == field, self.instructions[d_instr]["fields"]))["range"])

    @staticmethod
    def get_extensions_matching_globs(globs):
        extensions = []
        for extension in globs:
            extensions.extend(glob.glob(os.path.join(__class__.opcodes_dir, extension), recursive=True))
        return [os.path.relpath(f, start=__class__.opcodes_dir) for f in extensions]

    def disassemble_bytes(self, byte_seq):
        ops = []
        while len(byte_seq) > 2:
            instr = int.from_bytes(byte_seq[0:4], byteorder="little")
            op = self.disassemble(instr)
            if op:
                if instr & 0xffff == 0 or instr & 3 != 3:
                    # Compressed or unimp
                    # assert(op == "unimp" or op.startswith("c."))
                    # print(op, byte_seq[:2].hex())
                    byte_seq = byte_seq[2:]
                else:
                    # print(op, byte_seq[:4].hex())
                    byte_seq = byte_seq[4:]
            else:
                op = "unknown"
                # print(op, byte_seq[:2].hex())
                byte_seq = byte_seq[2:]
            ops += [op]
        return ops
