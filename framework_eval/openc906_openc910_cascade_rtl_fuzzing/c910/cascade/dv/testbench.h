// Copyright Flavien Solt, ETH Zurich.
// Licensed under the General Public License, Version 3.0, see LICENSE for details.
// SPDX-License-Identifier: GPL-3.0-only

#include "Vc910_big_soc.h"
#include "verilated.h"

#include "Vc910_big_soc__Syms.h" 
#include "Vc910_big_soc___024root.h"

#if VM_TRACE
#if VM_TRACE_FST
#include <verilated_fst_c.h>
#else
#include <verilated_vcd_c.h>
#endif // VM_TRACE_FST
#endif // VM_TRACE

#include <iostream>
#include <stdlib.h>

#ifndef TESTBENCH_H
#define TESTBENCH_H

#define MAX_DELAY 5

const int kResetLength = 5;
#if VM_TRACE
// Depth of the trace.
const int kTraceLevel = 6;
#endif // VM_TRACE

typedef Vc910_big_soc Module;

enum tick_req_type_e {
  REQ_NONE,
  REQ_STOP,
  REQ_INTREGDUMP,
  REQ_FLOATREGDUMP
};

typedef struct {
  enum tick_req_type_e type;
  __uint128_t content;
} tick_req_t;

// This class implements elementary interaction with the design under test.
class Testbench {
 public:
  Testbench(const std::string &trace_filename = "")
      : module_(new Module), tick_count_(0l) {
#if VM_TRACE
#if VM_TRACE_FST
    trace_ = new VerilatedFstC;
#else // VM_TRACE_FST
    trace_ = new VerilatedVcdC;
#endif // VM_TRACE_FST
    module_->trace(trace_, kTraceLevel);
    trace_->open(trace_filename.c_str());
#endif // VM_TRACE
  // Debug
  //   if(!module_)
  //     std::cout << "We couldn't find a module! Please fix this" << std::endl;
  //   else
  //     std::cout << "Congrats, the module is loaded. Here's the pointer: " << &module_ << std::endl;
  }

  ~Testbench(void) { close_trace(); }

  void reset(void) {
    module_->rst_ni = 1;
    this->tick(1);
    module_->rst_ni = 0;
    this->tick(kResetLength);
    module_->rst_ni = 1;
  }

  void close_trace(void) {
#if VM_TRACE  
    trace_->close();
#endif // VM_TRACE
  }

  int instructions_count(void){
    return module_->instructions_count;
  }

int delay = 0;
//int first_dump = 1;
//__uint64_t last_dump = 0;
int writing_started = 0;

  /**
   * Performs one or multiple clock cycles.
   *
   * @param num_ticks the number of ticks to perform.
   */
   // @return false.
  tick_req_t tick(int num_ticks = 1, bool false_tick = false) {
    tick_req_t ret;
    ret.type = REQ_NONE;
    for (size_t i = 0; i < num_ticks || num_ticks == -1; i++) {
      tick_count_++;

      module_->clk_i = 0;
      module_->eval();

#if VM_TRACE
      trace_->dump(5 * tick_count_ - 1);
#endif // VM_TRACE

      module_->clk_i = !false_tick;
      //Verilated::timeInc(1);
      module_->eval();

#if VM_TRACE
      trace_->dump(5 * tick_count_);
#endif // VM_TRACE
        
      if (((module_->data_mem_req & 1) == 1 && (module_->data_mem_we & 1) == 1) || delay > 0 ){        

        __uint64_t wdata = 0; // 64-bit registers
        wdata |= (static_cast<__uint64_t>(module_->data_mem_wdata[1]) << 32);
        wdata |= static_cast<__uint64_t>(module_->data_mem_wdata[0]);    

        // Debug
        // __uint128_t rdata = 0; // 128-bit words
        // rdata |= (static_cast<__uint128_t>(module_->data_mem_rdata[3]) << 96);
        // rdata |= (static_cast<__uint128_t>(module_->data_mem_rdata[2]) << 64);    
        // rdata |= (static_cast<__uint128_t>(module_->data_mem_rdata[1]) << 32);
        // rdata |= static_cast<__uint128_t>(module_->data_mem_rdata[0]);    
        // __uint64_t rdatahi = (__uint64_t) (rdata >> 64);
        // __uint64_t rdatalo = (__uint64_t) rdata;
        // std::cout << "Testbench::Debug> Signals: addr: " << module_->waddr << " + mask: " << (module_->waddr & 0x7FFFFFFFULL) << " + req: " << (module_->data_mem_req & 1) << std::endl;
        //       //std::cout << "we: " << (module_->data_mem_we & 1) << " + wdata: " << wdata << " + rdata: " << rdatahi << rdatalo << " + strobe: " << module_->data_mem_strb << std::endl;
        //       std::cout << "we: " << (module_->data_mem_we & 1) << " + wdata: " << wdata << " + tick: " << tick_count_ << " + strobe: " << module_->data_mem_strb << std::endl;
        //std::cout << "Testbench::Debug> first_dump: " << first_dump << " delay: " << delay << std::endl;
        if ((module_->waddr & 0x7FFFFFFFULL) == 0x10000ULL) {
          // Stop request
          if (ret.type != REQ_NONE)
              std::cerr << "WARNING: Missed a request during a batch of ticks." << std::endl;
          ret.type = REQ_STOP;
        } 
        // GPR dump request
        else if ((module_->waddr & 0x7FFFFFFFULL) == 0x10010ULL && module_-> data_mem_strb == 0xFF) //began writing 16 bytes
          writing_started = 1;
        else if ((module_->waddr & 0x7FFFFFFFULL) == 0x10020ULL && module_-> data_mem_strb == 0xFF && writing_started){ //done writing 16 bytes
          if (ret.type != REQ_NONE)
              std::cerr << "WARNING: Missed a request during a batch of ticks." << std::endl;
          // if (first_dump == 1)
          //     first_dump = 0;

          ret.type = REQ_INTREGDUMP;
          ret.content = wdata; 
          //last_dump = wdata;
          writing_started = 0;
          delay = 0;
        } 
        // FGPR dump request
        else if ((module_->waddr & 0x7FFFFFFFULL) == 0x10030ULL && module_-> data_mem_strb == 0xFF00) //began writing 16 bytes
          writing_started = 1;
        else if ((module_->waddr & 0x7FFFFFFFULL) == 0x10040ULL && module_-> data_mem_strb == 0xFF00 && writing_started){ //done writing 16 bytes
          if (ret.type != REQ_NONE)
              std::cerr << "WARNING: Missed a request during a batch of ticks." << std::endl;
          // if (first_dump == 1)
          //     first_dump = 0;

          __uint64_t wdata = 0; // 64-bit registers
          wdata |= (static_cast<__uint64_t>(module_->data_mem_wdata[3]) << 32);
          wdata |= static_cast<__uint64_t>(module_->data_mem_wdata[2]);  

          ret.type = REQ_FLOATREGDUMP;
          ret.content = wdata; 
          //last_dump = wdata;
          writing_started = 0;
          delay = 0;
        }
        else if (delay < MAX_DELAY){
          delay += 1;
        }
        else {
          delay = 0;
        }
      }
      module_->clk_i = 0;
      module_->eval();

#if VM_TRACE
      trace_->dump(5 * tick_count_ + 2);
      trace_->flush();
#endif // VM_TRACE
    }
    return ret;
  }

  std::unique_ptr<Module> module_;
 private:
  vluint32_t tick_count_;

#if VM_TRACE
#if VM_TRACE_FST
  VerilatedFstC *trace_;
#else // VM_TRACE_FST
  VerilatedVcdC *trace_;
#endif // VM_TRACE_FST
#endif // VM_TRACE
};

#endif // TESTBENCH_H