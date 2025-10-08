// Copyright 2022 Flavien Solt, ETH Zurich.
// Licensed under the General Public License, Version 3.0, see LICENSE for details.
// SPDX-License-Identifier: GPL-3.0-only

#include "testbench.h"
#include "ticks.h"

#define RUNMORETICKS_AFTER_STOP 50 // Run a bit longer in case something interesting still happens
static inline long tb_run_ticks_stoppable(Testbench *tb, int simlen, bool reset = false) {
  if (reset)
    tb->reset();

  bool got_stop_req = false;
  int curr_int_req_dump_id = 1;
  int curr_float_req_dump_id = 0;
  int remaining_before_stop = RUNMORETICKS_AFTER_STOP;

  bool first_instruction = false;

  auto start = std::chrono::steady_clock::now();

  auto time_to_first_i = start;

  size_t step_id = 0;
  for (; step_id < simlen; step_id++) {
    tick_req_t tick_req = tb->tick();

    if(!first_instruction) {
      int instr_tmp = tb->instructions_count();
      if(instr_tmp != 0) {
        time_to_first_i = std::chrono::steady_clock::now();
        first_instruction = true;
      }
    }

    // Debug
    // std::cout << "DEBUG: Cycle " << step_id << ": tick_req.type = " << tick_req.type << std::endl;

    // Check whether we got a register dump request.
    // __uint128_t content = tick_req.content;
    // uint64_t high = (uint64_t)(content >> 64);  // Upper 64 bits
    // uint64_t low = (uint64_t)(content);         // Lower 64 bits

    uint64_t content = tick_req.content;

    if (tick_req.type == REQ_INTREGDUMP) {
      // printf("Dump of reg x%02d: 0x%016lx%016lx.\n", curr_int_req_dump_id, high, low);
      printf("Dump of reg x%02d: 0x%016lx.\n", curr_int_req_dump_id, content);
      curr_int_req_dump_id++;
    } else if (tick_req.type == REQ_FLOATREGDUMP) {
      // printf("Dump of reg f%02d: 0x%016lx%016lx.\n", curr_float_req_dump_id, high, low);
      printf("Dump of reg f%02d: 0x%016lx.\n", curr_float_req_dump_id, content);
      curr_float_req_dump_id++;
    }

    // Check whether stop has been requested.
    if (!got_stop_req &&
        tick_req.type == REQ_STOP) {
      std::cout << "Found a stop request. Stopping the benchmark after " << RUNMORETICKS_AFTER_STOP << " more ticks." << std::endl;
      got_stop_req = true;
    }

    // Decrement the chrono and maybe stop if stop request has been detected.
    if (got_stop_req)
      if (remaining_before_stop-- == 0)
        break;

    // "Natural" stop since SIMLEN has been reached
    if (step_id == simlen-1)
      std::cout << "Reached SIMLEN (" << simlen << " cycles). Stopping." << std::endl;
  }

  auto stop = std::chrono::steady_clock::now();
  long ret = std::chrono::duration_cast<std::chrono::milliseconds>(stop - start).count();
  
  int instructions = tb->instructions_count();
  double seconds = ret / 1000.0;
  double real_time_ips = instructions / seconds;
  long post_setup = std::chrono::duration_cast<std::chrono::milliseconds>(stop - time_to_first_i).count();
  double post_setup_seconds = post_setup / 1000.0;
  double post_setup_ips = instructions / post_setup_seconds;
  std::cout << "VERILATOR > Realtime IPS: " << real_time_ips << " instr/s" << std::endl;
  std::cout << "          > Post-Setup IPS: " << post_setup_ips << " instr/s" << std::endl;
  std::cout << "          > Executed Instr: " << instructions << " instr " << std::endl;
  // std::cout << "> Times: Start: " << std::chrono::duration_cast<std::chrono::milliseconds>(start).count() << " Time to first: " 
  // << std::chrono::duration_cast<std::chrono::milliseconds>(time_to_first_i).count() << " Stop: " << std::chrono::duration_cast<std::chrono::milliseconds>(stop).count() << std::endl;

  // std::cout << "Duration: " << step_id << " cycles. Stopping." << std::endl;

  return ret;
}

/**
 * Runs the testbench.
 *
 * @param tb a pointer to a testbench instance
 * @param simlen the number of cycles to run
 */
long run_test(Testbench *tb, int simlen) {
  return tb_run_ticks_stoppable(tb, simlen, true);
}


int main(int argc, char **argv, char **env) {

  auto now_start = std::chrono::system_clock::now();
  auto start_time = std::chrono::duration_cast<std::chrono::milliseconds>(now_start.time_since_epoch());

  Verilated::commandArgs(argc, argv);
  Verilated::traceEverOn(VM_TRACE);
#ifdef HAS_COVERAGE
  char *coveragepath;
  coveragepath = getenv("COVERAGEFILE");
#endif // HAS_COVERAGE

  ////////
  // Get the env vars early to avoid Verilator segfaults.
  ////////

  std::cout << "Starting getting env variables." << std::endl;

  int simlen = get_sim_length_cycles(LEADTICKS);

  ////////
  // Initialize testbench.
  ////////

  Testbench *tb = new Testbench(cl_get_tracefile());

  auto now_launch = std::chrono::system_clock::now();
  auto launch_time = std::chrono::duration_cast<std::chrono::milliseconds>(now_launch.time_since_epoch());
  //std::cout << "Testbench launched at : " << launch_time.count() << std::endl;

  auto startup_time = launch_time - start_time;
  std::cout << "VERILATOR > Time for c910 to launch: " << startup_time.count()/1000 << "s " << startup_time.count()%1000 << "ms." << std::endl;

  ////////
  // Run the lead ticks.
  ////////

  long duration = run_test(tb, simlen);

#ifdef HAS_COVERAGE
  // Write the coverage if needed
  if (coveragepath != NULL && strlen(coveragepath)) {
    std::cout << "Writing coverage to " << coveragepath << std::endl;
    Verilated::threadContextp()->coveragep()->write(coveragepath);
  } else { 
    std::cout << "Not writing coverage." << std::endl;
  }
#endif // HAS_COVERAGE

#if !VM_TRACE
  std::cout << "Testbench complete!" << std::endl;
  std::cout << "Elapsed time: " << std::dec << duration << "." << std::endl;
#else // VM_TRACE
  std::cout << "Testbench with traces complete!" << std::endl;
  std::cout << "Elapsed time (traces enabled): " << std::dec << duration << "." << std::endl;
#endif // VM_TRACE

  delete tb;
  exit(0);
}