# Copyright 2023 Flavien Solt, ETH Zurich.
# Licensed under the General Public License, Version 3.0, see LICENSE for details.
# SPDX-License-Identifier: GPL-3.0-only

# This script reduces a single program.

# sys.argv[1]: design name
# sys.argv[2]: num of cores allocated to fuzzing
# sys.argv[3]: offset for seed (to avoid running the fuzzing on the same instances over again)

from cascade.reduce import reduce_program
from cascade.toleratebugs import tolerate_bug_for_eval_reduction
from common.profiledesign import profile_get_medeleg_mask
from common.spike import calibrate_spikespeed
from common.designcfgs import get_design_cascade_path

import os

if __name__ == '__main__':
    if "CASCADE_ENV_SOURCED" not in os.environ:
        raise Exception("The Cascade environment must be sourced prior to running the Python recipes.")

    # design_name = 'cva6'
    # descriptor = (489442, design_name, 6, 48, False)

    # design_name = 'openc906-cascade'

    # descriptor = (542563, design_name, 44, 92, False)
    # descriptor = (109837, design_name, 21, 89, False)
    # descriptor = (473780, design_name, 15, 12, True)
    # descriptor = (533394, design_name, 33, 22, False)
    #descriptor = (762466, 'openc910-cascade', 3556, 62, True)

    ### C910 buggy programs ###
    # Some Lab33 mismatches
    #descriptor = (139563, 'openc910-cascade', 13222, 56, True)
    #descriptor = (1038428, 'openc910-cascade', 15440, 68, True)
    #descriptor = (634932, 'openc910-cascade', 16041, 80, True)
    #descriptor = (343100, 'openc910-cascade', 17196, 99, True)

    # Lab33 timeouts
    #descriptor = (313239, 'openc910-cascade', 10209, 70, True)
    #descriptor = (528289, 'openc910-cascade', 13717, 55, True)
    #descriptor = (1023184, 'openc910-cascade', 15848, 97, True)

    # Lab33 failures 19, 23-26, 28, 32 (timeouts)
    #descriptor = (587156, 'openc910-cascade', 17326, 87, True)
    #descriptor = (86282, 'openc910-cascade', 20389, 36, True)

    # descriptors = [
    #     (106763, 'openc910-cascade', 20600, 96, True)
    #     (901761, 'openc910-cascade', 22820, 62, False)
    #     (993067, 'openc910-cascade', 24281, 87, True)
    # ]

    # indices = [
    #     'fail24'
    #     'fail25'
    #     'fail26'
    # ]

    # descriptors = [
    #     (440730, 'openc910-cascade', 28449, 98, True),
    #     (392953, 'openc910-cascade', 29072, 43, True)
    # ]

    # indices = [
    #     'fail28',
    #     'fail32'
    # ]

    ### C906 buggy programs ###
    #descriptors_1 = [
        # (417803, 'openc906-cascade', 779, 48, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (743416, 'openc906-cascade', 788, 82, True), # Bug similar to mepc bug @c910 -> mepc is off by 4 bytes
        # (645126, 'openc906-cascade', 2726, 57, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (562017, 'openc906-cascade', 3215, 91, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (387482, 'openc906-cascade', 5580, 76, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (322791, 'openc906-cascade', 5722, 52, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (855962, 'openc906-cascade', 6059, 62, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        ## (1031872, 'openc906-cascade', 7395, 11, False), # No aparent bug; just regular timeout after regular fuzz
        # (389796, 'openc906-cascade', 7717, 75, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (74530, 'openc906-cascade', 7962, 60, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (765967, 'openc906-cascade', 8942, 11, False), # No aparent bug; just regular timeout
        ## (535849, 'openc906-cascade', 9942, 14, False), # No aparent bug; just regular timeout after regular fuzz
        # (965906, 'openc906-cascade', 11687, 67, True), # Bug similar to mepc bug; mcause seems to be off by (at least) 4 bytes 
        ## (121665, 'openc906-cascade', 13454, 16, False), # No aparent bug; just regular timeout after regular fuzz
        ## (561235, 'openc906-cascade', 13584, 13, False), # No aparent bug; just regular timeout after regular fuzz
        # (811713, 'openc906-cascade', 14071, 62, True), # No aparent bug; just regular timeout
        # (535534, 'openc906-cascade', 14497, 94, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (949098, 'openc906-cascade', 14940, 86, True), # Bug similar to mepc bug @c910 -> mepc is off by 4 bytes; it's off in another REG which gets XORed into mismatching REG
        # (856860, 'openc906-cascade', 15410, 97, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (648577, 'openc906-cascade', 16250, 86, True) # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
    #]

    #indices_1 = [
        # 'fail8',
        # 'fail9',
        # 'fail21',
        # 'fail26',
        # 'fail56',
        # 'fail58',
        # 'fail60',
        ## 'fail73', # No aparent bug; just regular timeout after regular fuzz
        # 'fail77',
        # 'fail80',
        # 'fail90', # No aparent bug; just regular timeout
        ## 'fail98', # No aparent bug; just regular timeout after regular fuzz
        # 'fail117',
        ## 'fail141', # No aparent bug; just regular timeout after regular fuzz
        ## 'fail144', # No aparent bug; just regular timeout after regular fuzz
        # 'fail148', # No aparent bug; just regular timeout
        # 'fail152',
        # 'fail157',
        # 'fail167',
        # 'fail177'
    #]

    #descriptors_2 = [
        # (145235, 'openc906-cascade', 16395, 49, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (845164, 'openc906-cascade', 16996, 47, True), # Bug similar to mepc bug; mcause seems to be off by 4 bytes 
        # (950969, 'openc906-cascade', 17513, 98, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        ## (606305, 'openc906-cascade', 17636, 11, False), # No aparent bug; just regular timeout after regular fuzz
        # (153912, 'openc906-cascade', 17730, 85, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (961685, 'openc906-cascade', 18029, 77, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (1026085, 'openc906-cascade', 18288, 72, True), # NOTE: Presents timeout - seems to jump to program end but then keep executing instructions - likely NOPs seemingly forever ; Diff includes 'x8' - block with address d003e7f4
        # (284105, 'openc906-cascade', 19154, 67, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (402475, 'openc906-cascade', 19246, 72, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        ## (568230, 'openc906-cascade', 19303, 20, False), # No aparent bug; just regular timeout after regular fuzz
        ## (738961, 'openc906-cascade', 20539, 16, False), # No aparent bug; just regular timeout after regular fuzz
        # (155227, 'openc906-cascade', 20909, 86, True), # NOTE: Presents timeout when reducing, mismatch x9 on regular exec ; Diff includes 'x5' - block with address d0006ed0
        # (618884, 'openc906-cascade', 21079, 10, False), # No aparent bug; just regular timeout after regular fuzz
        # (895834, 'openc906-cascade', 24209, 94, True), # NOTE: Presents timeout - seems to jump to program end but then keep executing instructions - likely NOPs seemingly forever  ; Diff includes 'x7' - jump at d00abe90
        ## (344928, 'openc906-cascade', 24285, 17, False), # No aparent bug; just regular timeout after regular fuzz
        # (392278, 'openc906-cascade', 24642, 56, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        ## (709206, 'openc906-cascade', 25234, 10, False), # No aparent bug; just regular timeout after regular fuzz
        # (545768, 'openc906-cascade', 25319, 82, False), # Bug similar to FP conversion @c910 (fcvt.lu.s) unexpected value converted and then XORed into mismatching register
        # (798326, 'openc906-cascade', 26229, 61, True), # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
        # (55921, 'openc906-cascade', 26498, 91, True) # Bug similar to most @c910 -> seems to load unexpected value from mem (0)
    #]

    # NOTE: After further inspection and efforts including stepping until select memory regions change using spike, it seems like FCVT.LU.S bugs don't have to do with the instruction itself,
    # but rather with previous stores which modified memory in an unexpected fashion, and then registers loading from previously-stored-to addresses yielding unexpected values upon conversion.

    #indices_2 = [
        # 'fail178',
        # 'fail185',
        # 'fail191',
        ## 'fail194', # No aparent bug; just regular timeout after regular fuzz
        # 'fail197',
        # 'fail199',
        # 'fail202', # NOTE: Presents timeout - seems to jump to program end but then keep executing instructions - likely NOPs seemingly forever ; Diff includes 'x8' - block with address d003e7f4
        # 'fail209',
        # 'fail210',
        ## 'fail211', # No aparent bug; just regular timeout after regular fuzz
        ## 'fail227', # No aparent bug; just regular timeout after regular fuzz
        # 'fail229', # NOTE: Presents timeout when reducing, mismatch x9 on regular exec ; Diff includes 'x5' - block with address d0006ed0
        ## 'fail230', # No aparent bug; just regular timeout after regular fuzz
        # 'fail269', # NOTE: Presents timeout - seems to jump to program end but then keep executing instructions - likely seemingly forever ; Diff includes 'x7' - jump at d00abe90
        ## 'fail270', # No aparent bug; just regular timeout after regular fuzz
        # 'fail276',
        ## 'fail282', # No aparent bug; just regular timeout after regular fuzz
        # 'fail284',
        # 'fail291',
        # 'fail294'
    #]

    ## Batch nº2 ## 

    descriptors_1 = [
        # (228612, 'openc906-cascade', 11327, 88, True),
        # (983716, 'openc906-cascade', 12242, 94, True),
        # (62394, 'openc906-cascade', 12970, 49, True),
        # (800273, 'openc906-cascade', 13659, 57, True),
        # (399017, 'openc906-cascade', 13804, 23, True), # Just caused issues on lab, but not on different machine
        # (373444, 'openc906-cascade', 14071, 81, True),
        # (908146, 'openc906-cascade', 14795, 83, True), # NOTE: Presents timeout.
        # (278818, 'openc906-cascade', 16086, 99, True),
        # (897885, 'openc906-cascade', 16253, 53, True),
        # (941950, 'openc906-cascade', 17082, 68, True),
        # (434200, 'openc906-cascade', 17815, 69, True),
        # (552969, 'openc906-cascade', 18082, 70, True),
        # (614291, 'openc906-cascade', 18603, 64, True),
        # (79778, 'openc906-cascade', 20610, 94, True),
        # (396333, 'openc906-cascade', 20729, 85, True),
        # (117460, 'openc906-cascade', 21040, 49, False), # NOTE: mismatching XOR - analyze this: x13 could be different, but why?
        # (580744, 'openc906-cascade', 21297, 82, True),
        # (559043, 'openc906-cascade', 22400, 58, True),
        # (877318, 'openc906-cascade', 23950, 96, True), # NOTE: mismatching XOR - analyze this: x7 could be different, but why?
        # (393913, 'openc906-cascade', 25476, 71, True),
        # (536713, 'openc906-cascade', 26419, 89, True),
    ]

    indices_1 = [
        # 'fail2_1', # Differing instr: d0006af4 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_2', # Differing instr: d00eaf30 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_3', # Differing instr: d0001e98 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_4', # Differing instr: d00a22d8 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_5', # Just caused issues on lab, but not on different machine
        # 'fail2_6', # Differing instr: d002efa4 ; One of the other unexpected load value variants, here the value loaded is a 4-byte value which differs from an expected 8-byte value.
        # 'fail2_7', # TODO: Presents timeout. Differing instr: d00d00d0
        # 'fail2_8', # Differing instr: d000f6c4 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_9', # Differing instr: d00ba794 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_10', # Differing instr: d008ff88 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_11', # Differing instr: d0003e70 ; MCAUSE seems to be off by at least 2 ('0x4' vs '0x2') in Verilator
        # 'fail2_12', # Differing instr: d005da20 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_13', # Differing instr: d003cd50 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_14', # Differing instr: d0001b6c ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_15', # Differing instr: d0058014 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_16', # TODO: Differing instr: d00073d8 ; Mismatch when including xor	x11,x11,x13 ->
        # 'fail2_17', # Differing instr: d0033540 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_18', # Differing instr: d001ae20 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_19', # TODO: Differing instr: d001165c ; Mismatch when including xor	x8,x7,x8 ->
        # 'fail2_20', # TODO: Differing instr: d0020c90 ; Mismatch due to unconditional branch, seems like the mismatching value is filtered out in 'ok' but exposed in 'buggy'
        # 'fail2_21', # Differing instr: d004b6b4 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
    ]

    descriptors_2 = [
        # (495560, 'openc906-cascade', 26511, 46, True),
        # (588642, 'openc906-cascade', 26744, 86, True),
        # (941527, 'openc906-cascade', 28109, 59, True),
        # (897066, 'openc906-cascade', 28688, 76, True),
        # (628130, 'openc906-cascade', 28749, 94, True),
        # (237893, 'openc906-cascade', 30234, 52, True),
        # (138352, 'openc906-cascade', 30798, 90, True),
        # (516506, 'openc906-cascade', 31708, 32, True),
        # (574602, 'openc906-cascade', 33318, 35, True),
        # (32586, 'openc906-cascade', 33447, 47, True),  # NOTE: mismatching XOR - analyze this: x20 could be different, but why?
        # (175801, 'openc906-cascade', 33468, 96, True),
        # (679006, 'openc906-cascade', 34484, 96, True),
        # (745206, 'openc906-cascade', 36260, 99, True),
        # (530945, 'openc906-cascade', 37642, 94, True), # NOTE: 7 mismatches... why?
        # (791147, 'openc906-cascade', 37807, 76, True),
        # (195413, 'openc906-cascade', 38540, 98, True), # NOTE: mismatching XOR - analyze this: x9 could be different, but why?
        # (50280, 'openc906-cascade', 38600, 79, True), # NOTE: Presents timeout.
        # (1008359, 'openc906-cascade', 39681, 57, True),
        # (1048300, 'openc906-cascade', 39738, 73, True),
        # (514987, 'openc906-cascade', 39996, 96, True),
        # (586176, 'openc906-cascade', 40447, 81, True)
    ]

    indices_2 = [
        # 'fail2_22', # Differing instr: d00126e8 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_23', # Differing instr: d0080f4c ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_24', # Differing instr: d00786f0 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_25', # Differing instr: d0054744 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_26', # Differing instr: d006d2b0 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_27', # Differing instr: d002b488 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_28', # Differing instr: d0016c50 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_29', # Differing instr: d0058a38 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_30', # Differing instr: d0065478 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_31', # TODO: Differing instr: d0007ae0 - xor x3,x20,x3 and mismatch is in x3 ->
        # 'fail2_32', # Differing instr: d0000d18 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_33', # Differing instr: d008a28c ; MCAUSE seems to be off by at least 4 ('0x6' vs '0x2') in Verilator
        # 'fail2_34', # Differing instr: d003850c ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_35', # TODO: 7 mismatches... what went wrong here?
        # 'fail2_36', # Differing instr: d0078af8 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_37', # TODO: Differing instr: d0010aac - xor x1,x9,x1 and mismatch is in x1 ->
        # 'fail2_38', # NOTE: Presents timeout. Differing instr: d0009340 - Seems to be an unconditional jump to a region of memory without mapped instructions -> intended SIGILL?
        # 'fail2_39', # Differing instr: d006a190 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_40', # Differing instr: d008ee0c ; MEPC seems to be off by 4
        # 'fail2_41', # Differing instr: d005d5b0 ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
        # 'fail2_42' # Differing instr: d0045a8c ; Seems to be yet another load unexpectedly loading a '0x0' in Verilator
    ]

    design_name = 'openc906-cascade'

    # # Optional
    # tolerate_bug_for_eval_reduction(design_name)

    calibrate_spikespeed(design_name)
    profile_get_medeleg_mask(design_name)

    for descriptor_i, index_i in zip(descriptors_2, indices_2):
        print('REDUCING PROGRAM ' + index_i)
        target_dir_exp = os.path.join(get_design_cascade_path(design_name), 'sw', 'fuzzsample', index_i)
        reduce_program(*descriptor_i, True, check_pc_spike_again=True, target_dir=target_dir_exp)

else:
    raise Exception("This module must be at the toplevel.")
