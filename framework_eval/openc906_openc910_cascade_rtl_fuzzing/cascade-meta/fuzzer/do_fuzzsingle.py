# Copyright 2023 Flavien Solt, ETH Zurich.
# Licensed under the General Public License, Version 3.0, see LICENSE for details.
# SPDX-License-Identifier: GPL-3.0-only

# This script executes a single program.

from cascade.fuzzfromdescriptor import fuzz_single_from_descriptor
from common.profiledesign import profile_get_medeleg_mask
from common.spike import calibrate_spikespeed
from cascade.toleratebugs import tolerate_bug_for_eval_reduction

import os
import time

if __name__ == '__main__':
    if "CASCADE_ENV_SOURCED" not in os.environ:
        raise Exception("The Cascade environment must be sourced prior to running the Python recipes.")
    
    ###descriptor = (762466, 'openc910-cascade', 3556, 62, True)

    ###descriptor = (734135, 'openc910-cascade', 937, 94, True)

    ###descriptor = (107939, 'openc910-cascade', 5076, 55, True)

    #descriptor = (1001391, 'openc910-cascade', 5047, 84, True)

    # c910 Lab33 Fail nº5
    ###descriptor = (495647, 'openc910-cascade', 6574, 93, True) # Mismatch likely after 'lh' with AND values from x30 to x12 through x15 and x4 (XOR)

    # c910 Lab33 Fail nº6
    ###descriptor = (905203, 'openc910-cascade', 7977, 77, True) # Mismatch likely after 'lhu' with AND values from x30 to x8 through x5 and x6 (XOR)

    # c910 Lab33 Fail nº7
    ###descriptor = (585792, 'openc910-cascade', 9941, 20, True) # Mismatch likely after 'lwu' with AND values from x30 to x23 through x2 and x18 (XOR)

    # c910 Lab33 Fail nº9
    ###descriptor = (863602, 'openc910-cascade', 11648, 79, True) # Mismatch likely after 'lwu' with AND values from x30 to x18 through x14 and x10 (XOR)

    # c910 Lab33 Fail nº10
    ###descriptor = (108644, 'openc910-cascade', 12636, 75, True) # Mismatch likely after 'lwu' with AND values from x30 to x10 through x12 and x6 (XOR)

    # c910 Lab33 Fail nº11
    # It follows a similar pattern to the above but no mtvec -> loads from an address retrieving an unexpected value
    ###descriptor = (205694, 'openc910-cascade', 12906, 94, True)

    # c910 Lab33 Fail nº12
    # It follows a similar pattern to the above but no mtvec -> loads from an address retrieving an unexpected value
    ### descriptor = (139563, 'openc910-cascade', 13222, 56, True)

    # c910 Lab33 Fail nº14
    ### descriptor = (133676, 'openc910-cascade', 14369, 71, True) # Mismatch likely after 'lwu' with AND values from x30 to x2 through x15 and x1 (XOR)

    # c910 Lab33 Fail nº15
    # It follows a similar pattern to the above but no mtvec -> loads from an address retrieving an unexpected value
    ### descriptor = (1038428, 'openc910-cascade', 15440, 68, True)

    # c910 Lab33 Fail nº17
    # It follows a similar pattern to the above but no mtvec -> loads from an address retrieving an unexpected value
    ## descriptor = (634932, 'openc910-cascade', 16041, 80, True)

    # c910 Lab33 Fail nº18
    # It follows a similar pattern to the above but no mtvec -> loads from an address retrieving an unexpected value
    ## descriptor = (343100, 'openc910-cascade', 17196, 99, True)

    # c910 Lab33 Fail nº8
    # When reduced, it presents the same pattern as the mismatches 
    # -> and with x30 and xor with other register
    # -> this either results in an unexpected address or an address whose contents aren't expected
    ##descriptor = (313239, 'openc910-cascade', 10209, 70, True)

    # c910 Lab33 Fail nº13
    # Same timeout pattern as nº8
    ##descriptor = (528289, 'openc910-cascade', 13717, 55, True)

    # c910 Lab33 Fail nº16
    # NOTE: Different Cause of timeout: Mismatch: csrrw	x9,mepc,x16
    ## descriptor = (1023184, 'openc910-cascade', 15848, 97, True)

    # c910 Lab33 Fail nº19
    # It follows a similar pattern to the above, likely not involving mtvec
    #descriptor = (587156, 'openc910-cascade', 17326, 87, True)

    # c910 Lab33 Fail nº20
    # It follows a similar pattern to the above, likely involving mtvec -> loads from an address retrieving an unexpected value
    #descriptor = (974521, 'openc910-cascade', 17665, 92, True)

    # c910 Lab33 Fail nº21
    # It follows a similar pattern to the above, likely not involving mtvec -> loads from an address retrieving an unexpected value
    #descriptor = (843396, 'openc910-cascade', 18291, 84, True)

    # c910 Lab33 Fail nº22
    # It follows a similar pattern to the above, likely not involving mtvec -> loads from an address retrieving an unexpected value
    #descriptor = (93862, 'openc910-cascade', 19849, 68, True)

    # c910 Lab33 Fail nº23
    # NOTE: instructions at d0002b5c, d0002b60. What seems to happen is the following:
    # The timeout seems to be due to a difference in addresses used to jump - even though neither addresses seem to point to instructions (?)
    # -> TODO: Find out what is really triggering the timeout
    #descriptor = (86282, 'openc910-cascade', 20389, 36, True)
    
    # c910 Lab33 Fail nº24
    # NOTE: instructions at d00104a4, d00104a8. The pattern here is a bit different:
    # -> X4 loads a likely unexpected value which leads to a timeout, which has repercussions down the line regarding branching
    # -> interestingly, loading from 0x0000 (instruction d00104c0) seemingly fixes this, even though the contents of 0x00000000
    #    should differ between Spike and Verilator testbench execution
    #descriptor = (106763, 'openc910-cascade', 20600, 96, True)
   
    # c910 Lab33 Fail nº25
    # NOTE: Different Cause of timeout: Mismatch: fcvt.lu.s	x8,f0,rtz
    #descriptor = (901761, 'openc910-cascade', 22820, 62, False)

    # c910 Lab33 Fail nº26
    # It follows a similar pattern to the above, likely not involving mtvec
    #descriptor = (993067, 'openc910-cascade', 24281, 87, True)

    # c910 Lab33 Fail nº27
    # It follows a similar pattern to the above, involving mtvec -> loads from an address retrieving an unexpected value
    #descriptor = (755300, 'openc910-cascade', 25415, 81, True)
   
    # c910 Lab33 Fail nº28
    # It follows a similar pattern to the above, likely not involving mtvec
    #descriptor = (440730, 'openc910-cascade', 28449, 98, True)

    # c910 Lab33 Fail nº29
    # It follows a similar pattern to the above, involving mtvec -> loads from an address retrieving an unexpected value
    #descriptor = (514959, 'openc910-cascade', 28525, 74, True)

    # c910 Lab33 Fail nº30
    # It follows a similar pattern to the above, involving mtvec -> loads from an address retrieving an unexpected value
    #descriptor = (550605, 'openc910-cascade', 28594, 83, True)

    # c910 Lab33 Fail nº31
    # It follows a similar pattern to the above, likely involving mtvec -> loads from an address retrieving an unexpected value
    #descriptor = (839055, 'openc910-cascade', 28980, 67, True)

    # c910 Lab33 Fail nº32
    # It follows a similar pattern to the above, not involving mtvec, and having a FPREG as rd
    #descriptor = (392953, 'openc910-cascade', 29072, 43, True)

    # c910 Lab33 Fail nº33
    # It follows a similar pattern to the above, likely involving mtvec -> loads from an address retrieving an unexpected value
    #descriptor = (1043955, 'openc910-cascade', 29641, 38, True)

    # tolerate_bug_for_eval_reduction(design_name)

    descriptor = (1026085, 'openc906-cascade', 18288, 72, True)
    
    design_name = descriptor[1]

    calibrate_spikespeed(design_name)

    # current_time_ms = int(time.time() * 1000)
    # print("Current time in milliseconds:", current_time_ms)

    profile_get_medeleg_mask(design_name)

    # current_time_ms = int(time.time() * 1000)
    # print("Current time post-medeleg in milliseconds:", current_time_ms)

    fuzz_single_from_descriptor(*descriptor, check_pc_spike_again=True)

else:
    raise Exception("This module must be at the toplevel.")
