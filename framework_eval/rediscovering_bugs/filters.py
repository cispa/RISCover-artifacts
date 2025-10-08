#! /usr/bin/env python3

# print(list(str(i) for i in inp.get_instructions()))

#
# HELPERS
#

from pyutils.riscv.riscv_instruction_collection import RiscvInstructionCollection
from pyutils.util import is_memory_read, is_memory_write, reg_num_to_name_gp, reg_num_to_name_fp

NaN32    = 0x7fc00000
NegNaN32 = 0xffc00000
NaN64    = 0x7ff8000000000000
NegNaN64 = 0xfff8000000000000

NaNs32 = [NaN32, NegNaN32]
NaNs64 = [NaN64, NegNaN64]
NaNs = [NaN32, NegNaN32, NaN64, NegNaN64]

def get_memory_target(inp, instr):
    if instr.rs1 == "x0":
        base = 0
    else:
        base = inp.regs[reg_num_to_name_gp[instr.rs1]]
    if hasattr(instr, "imm12"):
        imm = instr.imm12
    else:
        imm = (instr.imm12hi << 5) | instr.imm12lo
    return base + imm

def is_access_to_hpc(instr):
    # access to performance counter
    # NOTE: for simplicty we assume there are 64 PMCs
    return instr.csr < 64

def is_access_to_unimplemented_csr(instr):
    # return true if the instruction reads from an unimplemented CSR
    # NOTE: there are 2**12 possible CSRs. For simplicity half of them are mandatory, the other ones illegal/not implemented
    return instr.csr > 2**11

def is_access_to_illegal_csr(instr):
    # return true if the instruction reads from CSR with illegal address
    return is_access_to_unimplemented_csr(instr)

def is_access_to_mandatory_csr(instr):
    # return true if the instruction reads from a mandatory CSR
    return not is_access_to_unimplemented_csr(instr)


# return true if the instruction is from the compressed instruction set
def is_compressed_instr(instr):
    return (instr.num & 3) != 3

def is_floating_point_calc_instr(instr):
    # return true if the instruction is a floating point calc instruction
    # rg --no-filename ^f rv* | awk '{print $1}' | sort | uniq | grep -v fence | grep -v fl | grep -v "fs[dhqsw]" | grep -v feq | sed -z 's/\n/", "/g' | clip
    return instr.mnemonic in ["fadd.d", "fadd.h", "fadd.q", "fadd.s", "fclass.d", "fclass.h", "fclass.q", "fclass.s", "fcvt.d.h", "fcvt.d.l", "fcvt.d.lu", "fcvt.d.q", "fcvt.d.s", "fcvt.d.w", "fcvt.d.wu", "fcvt.h.d", "fcvt.h.l", "fcvt.h.lu", "fcvt.h.q", "fcvt.h.s", "fcvt.h.w", "fcvt.h.wu", "fcvt.l.d", "fcvt.l.h", "fcvt.l.q", "fcvt.l.s", "fcvt.lu.d", "fcvt.lu.h", "fcvt.lu.q", "fcvt.lu.s", "fcvt.q.d", "fcvt.q.h", "fcvt.q.l", "fcvt.q.lu", "fcvt.q.s", "fcvt.q.w", "fcvt.q.wu", "fcvt.s.d", "fcvt.s.h", "fcvt.s.l", "fcvt.s.lu", "fcvt.s.q", "fcvt.s.w", "fcvt.s.wu", "fcvt.w.d", "fcvt.w.h", "fcvt.w.q", "fcvt.w.s", "fcvt.wu.d", "fcvt.wu.h", "fcvt.wu.q", "fcvt.wu.s", "fdiv.d", "fdiv.h", "fdiv.q", "fdiv.s", "fmadd.d", "fmadd.h", "fmadd.q", "fmadd.s", "fmax.d", "fmax.h", "fmax.q", "fmax.s", "fmin.d", "fmin.h", "fmin.q", "fmin.s", "fmsub.d", "fmsub.h", "fmsub.q", "fmsub.s", "fmul.d", "fmul.h", "fmul.q", "fmul.s", "fmv.d.x", "fmv.h.x", "fmv.w.x", "fmv.x.d", "fmv.x.h", "fmv.x.w", "fnmadd.d", "fnmadd.h", "fnmadd.q", "fnmadd.s", "fnmsub.d", "fnmsub.h", "fnmsub.q", "fnmsub.s", "fsgnj.d", "fsgnj.h", "fsgnj.q", "fsgnj.s", "fsgnjn.d", "fsgnjn.h", "fsgnjn.q", "fsgnjn.s", "fsgnjx.d", "fsgnjx.h", "fsgnjx.q", "fsgnjx.s", "fsub.d", "fsub.h", "fsub.q", "fsub.s"]

def fpu_is_disabled():
    # return true if the CPU's FPU is disabled
    # NOTE: we assume the FPU can be disabled during fuzzing
    return True

def is_dependant(instr, depend_on):
    # check if there is a dependency chain between i1 and i2
    if hasattr(depend_on, "rd"):
        if hasattr(instr, "rs1"):
            if instr.rs1 == depend_on.rd:
                return True
        if hasattr(instr, "rs2"):
            if instr.rs2 == depend_on.rd:
                return True
        if hasattr(instr, "rs3"):
            if instr.rs3 == depend_on.rd:
                return True
    return False

# def is_single_precision(inst):
#     # return true if the instruction uses single precision operands
#     return inst.mnemonic.endswith(".s")

# def is_double_precision(inst):
#     # return true if the instruction uses double precision operands
#     return inst.mnemonic.endswith(".d")

##############################################
# FILTERS
##############################################

# VexRiscv

def filter_v1(inp):
    triggers = [
      "fcvt.s.w",
      "fcvt.s.wu",
      "fcvt.s.l",
      "fcvt.s.lu"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False


def filter_v2(inp):
    triggers = [
      "fmin.s",
      "fmin.d"
    ]
    for j, i1 in enumerate(inp.get_instructions()):
        if i1.mnemonic in triggers:
            if inp.regs[reg_num_to_name_fp[i1.rs1]] in NaNs64 or inp.regs[reg_num_to_name_fp[i1.rs2]] in NaNs64:
                return True
    return False


def filter_v3(inp):
    triggers = [
      "fcvt.d.s"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False


def filter_v4(inp):
    triggers = [
      "fcvt.w.s",
      "fcvt.wu.s",
      "fcvt.l.s",
      "fcvt.lu.s",
      "fcvt.d.s",
      "fmul.s",
      "fadd.s",
      "fsub.s",
      "fdiv.s"
    ]

    for j, i1 in enumerate(inp.get_instructions()):
        if i1.mnemonic in triggers:
            # Go through all following instructions
            for i2 in inp.get_instructions()[j+1:]:
                if i2.mnemonic in triggers:
                    if is_dependant(i2, i1):
                        return True
    return False


def filter_v5(inp):
    triggers = [
      "fle.s",
      "fle.d",
      "feq.s",
      "feq.d"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            if i1.rs1 == i1.rs2:
                return True
    return False

def filter_v6(inp):
    triggers = [
      "flt.s"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            if i1.rs1 == i1.rs2:
                return True
    return False

def filter_v7(inp):
    triggers = [
      "fsqrt.s",
      "fsqrt.d"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False

def filter_v8(inp):
    triggers = [
      "fmul.s",
      "fmul.d",
      "fdiv.s",
      "fdiv.d"
    ]
    triggers2 = [
      "fcvt.l.s",
      "fcvt.lu.s",
      "fcvt.s.w",
      "fcvt.s.wu",
      "fcvt.s.l",
      "fcvt.s.lu",
      "fcvt.d.s"
    ]
    for j, i1 in enumerate(inp.get_instructions()):
        if i1.mnemonic in triggers:
            # Go through all following instructions
            for i2 in inp.get_instructions()[j+1:]:
                if i2.mnemonic in triggers2:
                    if is_dependant(i2, i1):
                        return True
    return False

def filter_v9(inp):
    triggers = [
      "fsqrt.s",
      "fsqrt.d"
      "fcvt.s.w",
      "fcvt.s.wu",
      "fcvt.s.l",
      "fcvt.s.lu",
      "fcvt.d.s",
      "fmin.s",
      "fmin.d",
      "fmul.s",
      "fadd.s",
      "fsub.s",
      "fdiv.s"
    ]
    for j, i1 in enumerate(inp.get_instructions()):
        if i1.mnemonic in triggers:
            # Go through all following instructions
            for i2 in inp.get_instructions()[j+1:]:
                if i2.mnemonic in triggers:
                    if is_dependant(i2, i1):
                        return True
    return False

# NOTE: fpu disabled
def filter_v10(inp):
    if not fpu_is_disabled():
        return False
    for i1 in inp.get_instructions():
        if is_floating_point_calc_instr(i1):
          return True
    return False

# NOTE: fpu disabled
def filter_v11(inp):
    if not fpu_is_disabled():
        return False
    triggers = [
      "fscsr"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False

def filter_v12(inp):
    # TODO: bug only triggers when it is speculatively executed
    return False
    for i1 in inp.get_instructions():
        if is_compressed_instr(i1):
            return True
    return False

# NOTE: priveleged CSR writing
def filter_v13(inp):
    triggers = [
      "csrrw"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            if i1.csr == 0xb02: # 0xb02 is the MINSTRET register
                return True
    return False

def filter_v14(inp):
    triggers = [
      "fcvt.s.w",
      "fcvt.s.wu",
      "fcvt.s.l",
      "fcvt.s.lu",
      "fcvt.d.s",
      "fmin.s",
      "fmin.d",
      "fmul.s",
      "fadd.s",
      "fsub.s",
      "fdiv.s"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False

#
# PicoRV32
#

CSR_instructions = (
    "csrrw"
    "csrrs"
    "csrrc"
    "csrrwi"
    "csrrsi"
    "csrrci"
)

# NOTE: unprivileged CSR writing
def filter_p1(inp):
    for i1 in inp.get_instructions():
        if i1.mnemonic in CSR_instructions and is_access_to_unimplemented_csr(i1):
            return True
    return False

# NOTE: unprivileged CSR reading
def filter_p2(inp):
    for i1 in inp.get_instructions():
        if i1.mnemonic in CSR_instructions and is_access_to_mandatory_csr(i1):
            return True
    return False

# NOTE: priveleged PMC CSR writing
def filter_p3(inp):
    for i1 in inp.get_instructions():
        if i1.mnemonic in CSR_instructions and is_access_to_hpc(i1):
            return True
    return False

# NOTE: priveleged (?) PMC CSR reading
def filter_p4(inp):
    for i1 in inp.get_instructions():
        if i1.mnemonic in CSR_instructions and is_access_to_hpc(i1):
            return True
    return False

# NOTE: priveleged (?) PMC CSR reading
def filter_p5(inp):
    for i1 in inp.get_instructions():
        # no further info provided by cascade paper/code
        if i1.mnemonic in CSR_instructions and is_access_to_hpc(i1):
            return True
    return False

def filter_p6(inp):
    triggers = [
      "fence",
      "fence.i",
      "sfence.vma"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False


#
# Kronos
#

def filter_k1(inp):
    # find read-after-write-after-write double hazard on register file
    # https://github.com/SonalPinto/kronos/issues/5
    for j1, i1 in enumerate(inp.get_instructions()):
        if not hasattr(i1, "rd"):
            continue
        hazard_reg = i1.rd
        first_instr_regs = [hazard_reg]
        if hasattr(i1, "rs1") and i1.rs1 != "x0":
            first_instr_regs += [i1.rs1]
        if hasattr(i1, "rs2") and i1.rs2 != "x0":
            first_instr_regs += [i1.rs2]

        for j2, i2 in enumerate(inp.get_instructions()[j1+1:]):
            if not hasattr(i2, "rd"):
                continue
            # Write to hazard reg again
            if not i2.rd == hazard_reg:
                continue
            # Don't use any of the previous registers
            if hasattr(i2, "rs1"):
                if i2.rs1 in first_instr_regs:
                    continue
            if hasattr(i2, "rs2"):
                if i2.rs2 in first_instr_regs:
                    continue

            for i3 in inp.get_instructions()[j1+1:][j2+1:]:
                # Now use the hazard reg as source
                if not ((hasattr(i3, "rs1") and i3.rs1 == hazard_reg) or (hasattr(i3, "rs2") and i3.rs2 == hazard_reg)):
                    continue
                return True
    return False

# def filter_k1(inp):
#     # find read-after-write-after-write double hazard
#     for j1, i1 in enumerate(inp.get_instructions()):
#         if not is_memory_write(i1.mnemonic):
#             continue
#         addr_reg = i1.rs1
#         if addr_reg == "x0":
#             continue
#         # We assert that every instruction uses that register and that none of the
#         # instructions modify it
#         dst1 = get_memory_target(inp, i1)
#         for j2, i2 in enumerate(inp.get_instructions()[j1+1:]):
#             if not is_memory_write(i2.mnemonic):
#                 # The instruction should not modify our addr register
#                 if hasattr(i2, "rd") and i2.rd == addr_reg:
#                     break
#                 continue
#             # Dont store the same value
#             if i1.rs2 == i2.rs2:
#                 continue
#             # We need the same address register
#             if addr_reg != i2.rs1:
#                 continue
#             # And the addr + immediate must be same
#             dst2 = get_memory_target(inp, i2)
#             if dst1 != dst2:
#                 continue
#             for i3 in inp.get_instructions()[j1+1:][j2+1:]:
#                 if not is_memory_read(i3.mnemonic):
#                     # The instruction should not modify our addr register
#                     if hasattr(i3, "rd") and i3.rd == addr_reg:
#                         break
#                     continue
#                 # We need the same address register
#                 if addr_reg != i3.rs1:
#                     continue
#                 # And the addr + immediate must be same
#                 dst3 = get_memory_target(inp, i3)
#                 if dst1 != dst3:
#                     continue
#                 return True
#     return False

# NOTE: unpriveleged CSR read
def filter_k2(inp):
    triggers = [
      "csrrs"
    ]
    for i1 in inp.get_instructions():
        # no further info provided by cascade paper/code
        if i1.mnemonic in triggers:
            return True
    return False

# NOTE: unpriveleged CSR write
def filter_k3(inp):
    for i1 in inp.get_instructions():
        if i1.mnemonic in CSR_instructions:
            if is_access_to_unimplemented_csr(i1) or is_access_to_illegal_csr(i1):
                return True
    return False

# NOTE: priveleged CSR write
def filter_k4(inp):
    # inaccurate inst count when minstret is written by software
    for j, i1 in enumerate(inp.get_instructions()):
        if i1.mnemonic in CSR_instructions and i1.csr == 0xb02: # 0xb02 is the MINSTRET register
            for i2 in inp.get_instructions()[j+1:]:
                if i2.mnemonic in CSR_instructions:
                    print("k4 nearly found with csr after", i2.csr, "target is", 0xb02)
                    if i2.csr == 0xb02:
                        return True
    return False

def filter_k5(inp):
    triggers = [
      "fence",
      "fence.i"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False


#
# CVA6
#

def filter_c1(inp):
    triggers = [
      "fmul.d"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False

def filter_c2(inp):
    triggers = [
      "fmul.s",
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            if inp.regs[reg_num_to_name_fp[i1.rs1]] in NaNs32 or inp.regs[reg_num_to_name_fp[i1.rs2]] in NaNs32:
                return True
    return False

def filter_c3(inp):
    triggers = [
      "fdiv.s",
      "fdiv.d"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            if inp.regs[reg_num_to_name_fp[i1.rs2]] in NaNs:
                return True
    return False

def filter_c4(inp):
    triggers = [
      "fcvt.s.w",
      "fcvt.s.wu",
      "fcvt.s.l",
      "fcvt.s.lu",
      "fcvt.d.s",
      "fmin.s",
      "fmin.d",
      "fmul.s",
      "fadd.s",
      "fsub.s",
      "fdiv.s"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False

def filter_c5(inp):
    triggers = [
      "fdiv.s",
      "fdiv.d",
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers and inp.regs[reg_num_to_name_fp[i1.rs1]] == 0 and inp.regs[reg_num_to_name_fp[i1.rs2]] == 0:
            return True
    return False

RDN = 0b010
RUP = 0b011
def filter_c6(inp):
    triggers = [
      "fdiv.d",
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers and i1.rm in [RDN, RUP] and inp.regs[reg_num_to_name_fp[i1.rs2]] == 0:
            return True
    return False

RTZ = 0b001
def filter_c7(inp):
    triggers = [
      "fdiv.d",
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers and i1.rm == 0b001 and inp.regs[reg_num_to_name_fp[i1.rs2]] == 0:
            return True
    return False

# Priveleged (?) PMC CSR read
def filter_c8(inp):
    for i1 in inp.get_instructions():
        if i1.mnemonic in CSR_instructions:
            return True
    return False

# Unpriveleged PMC CSR read/write
def filter_c9(inp):
    for i1 in inp.get_instructions():
        if i1.mnemonic in CSR_instructions:
            return True
    return False

def filter_c10(inp):
    triggers = [
      "fcvt.d.s"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            if inp.regs[reg_num_to_name_fp[i1.rs1]] in NaNs64:
                return True
    return False


#
# BOOM
#

def filter_b1(inp):
    triggers = [
      "fdiv.s",
      "fsqrt.s"
    ]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True


#
# Yosys
#

def filter_y1(inp):
    # TODO: no info provded by cascade, except "logic bug in the FPU" :(
    for i1 in inp.get_instructions():
        if is_floating_point_calc_instr(i1):
            return True

#
# GhostWrite
#
def filter_gw(inp):
    triggers = ["vse128.v", "vsse128.v", "vse256.v", "vsse256.v", "vse512.v", "vsse512.v", "vse1024.v", "vsse1024.v"]
    for i1 in inp.get_instructions():
        if i1.mnemonic in triggers:
            return True
    return False

#
# C906 hang
#
def filter_c906_hang(inp):
    triggers = ["th.lbib", "th.ldia", "th.lbia", "th.lwuia", "th.lbuia", "th.lbuib", "th.ldib", "th.lhuib", "th.lwuib", "th.lwib", "th.lhuia", "th.lhia", "th.lwia", "th.lhib"]
    for j1, i1 in enumerate(inp.get_instructions()):
        if i1.mnemonic not in triggers:
            continue
        target_reg = i1.rd
        if i1.rs1 != target_reg:
            continue
        for j2, i2 in enumerate(inp.get_instructions()[j1+1:]):
            if i2.mnemonic not in CSR_instructions:
                continue
            if i2.rd != target_reg:
                continue
            for j3, i3 in enumerate(inp.get_instructions()[j1+1:][j2+1:]):
                if hasattr(i3, "rd") and i3.rd == target_reg:
                    return True
                if hasattr(i3, "rs1") and i3.rs1 == target_reg:
                    return True
                if hasattr(i3, "rs2") and i3.rs2 == target_reg:
                    return True
    return False


all_filters = {
     "v1": filter_v1,
     "v2": filter_v2,
     "v3": filter_v3,
     "v4": filter_v4,
     "v5": filter_v5,
     "v6": filter_v6,
     "v7": filter_v7,
     "v8": filter_v8,
     "v9": filter_v9,
    # "v10": filter_v10,
    # "v11": filter_v11,
    # "v12": filter_v12,
    # "v13": filter_v13,
    "v14": filter_v14,

     # "p1": filter_p1,
     # "p2": filter_p2,
     # "p3": filter_p3,
     # "p4": filter_p4,
     # "p5": filter_p5,
     "p6": filter_p6,

     "k1": filter_k1,
     # "k2": filter_k2,
     # "k3": filter_k3,
     # "k4": filter_k4,
     "k5": filter_k5,

     "c1": filter_c1,
     "c2": filter_c2,
     "c3": filter_c3,
     "c4": filter_c4,
     "c5": filter_c5,
     "c6": filter_c6,
     "c7": filter_c7,
     # "c8": filter_c8,
     # "c9": filter_c9,
     "c10": filter_c10,

     "b1": filter_b1,
     # b2 is aliased below

     # Out of scope because we don't know what the bug is
     # "y1": filter_y1

     "gw": filter_gw,
     "c906_hang": filter_c906_hang,
}
aliases = {
     # "b2": "k4",
}
never_found = ["v12"]

def get_aliases(l):
    a = []
    for new_name, name in aliases.items():
        if name in l:
            a+=[new_name]
    return a
