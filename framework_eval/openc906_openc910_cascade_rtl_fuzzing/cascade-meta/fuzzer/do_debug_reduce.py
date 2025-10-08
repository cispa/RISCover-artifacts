# Copyright 2023 Flavien Solt, ETH Zurich.
# Licensed under the General Public License, Version 3.0, see LICENSE for details.
# SPDX-License-Identifier: GPL-3.0-only

# This is a debug script.

from cascade.debug.debugreduce import debug_top
from common.profiledesign import profile_get_medeleg_mask
from common.spike import calibrate_spikespeed
from cascade.toleratebugs import tolerate_bug_for_eval_reduction

import os

if __name__ == '__main__':
    if "CASCADE_ENV_SOURCED" not in os.environ:
        raise Exception("The Cascade environment must be sourced prior to running the Python recipes.")

    design_name = 'openc910-cascade'
    descriptor = (139563, 'openc910-cascade', 13222, 56, True)

    calibrate_spikespeed(design_name)
    profile_get_medeleg_mask(design_name)

    #debug_top(*descriptor, 1, 0, 0xd00063d8)
    debug_top(*descriptor, 1, 0, 0xf8cc)

else:
    raise Exception("This module must be at the toplevel.")
