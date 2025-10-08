# Makefile for Vc906_big_soc with automatic inclusion of all .v / .sv files of the RTL design

ifeq "" "$(CASCADE_ENV_SOURCED)"
$(error Please re-source env.sh first, in the meta repo, and run from there, not this repo. See README.md in the meta repo)
endif

PYTHON ?= python3
RESOURCEWRAPPER_TAG ?= c906

TOP_MODULE = c906_big_soc
TOP_SOC = c906_big_soc
TOP_EXECUTABLE_NAME = V$(TOP_SOC)

TARGET_NAMES = vanilla

THREADS = 8

include $(CASCADE_DESIGN_PROCESSING_ROOT)/common/design.mk

# All relevant Verilog and header files for preprocessing
SOC_SV = \
  $(wildcard ../C906_RTL_FACTORY/gen_rtl/tdt/rtl/**/*.v) \
  $(wildcard ../C906_RTL_FACTORY/gen_rtl/**/**/*.v) \
  $(wildcard ../smart_run/logical/ahb/*.v) \
  $(wildcard ../smart_run/logical/apb/*.v) \
  $(wildcard ../smart_run/logical/axi/*.v) \
  $(wildcard ../smart_run/logical/common/*.v) \
  $(wildcard ../smart_run/logical/gpio/*.v) \
  $(wildcard ../smart_run/logical/mem/*.v) \
  $(wildcard ../smart_run/logical/bus/*.v) \
  $(wildcard ../smart_run/logical/clk/*.v) \
  $(wildcard ../smart_run/logical/uart/*.v) \

 # dv/sv/tb_top.sv
 # $(wildcard ../smart_run/logical/**/*.v)

# SOC_BIG = \
# 	src/c906_big_soc.sv # Need to append it since Morty won't accept DPI-C imports...

SOC_H = \
  $(wildcard ../C906_RTL_FACTORY/gen_rtl/**/**/*.h) \
  $(wildcard ../C906_RTL_FACTORY/gen_rtl/**/**/**/*.h) \

# Directory for generated files
generated/out: 
	mkdir -p generated/out

# Target to preprocess Verilog and header files, then compile with Morty
generated/out/vanilla.sv: $(SOC_H) $(SOC_SV) | generated/out
	@echo "Preprocessing Verilog and header files..."
	@cat $(SOC_H) > combined_dep.sv
	@echo "Running Morty on preprocessed file..."
	@morty --graph_file module_map.dot --propagate_defines combined_dep.sv $(SOC_SV) -o $@
#	@cat $(SOC_BIG) >> $@
	@rm combined_dep.sv
	@touch $@.log
	@dot -Tpng module_map.dot -o module_map.png

# Core files
CORE_FILES_NOTRACE = $(patsubst %,run_%_notrace.core, $(TARGET_NAMES))
$(CORE_FILES_NOTRACE): run_%.core: run_%.core.template
	$(PYTHON) $(CASCADE_PYTHON_COMMON)/gen_corefiles.py $< $@

# Phony targets for preparation
PREPARE_TARGETS_NOTRACE = $(patsubst %,prepare_%_notrace, $(TARGET_NAMES))

.PHONY: $(PREPARE_TARGETS_NOTRACE)
$(PREPARE_TARGETS_NOTRACE): prepare_%_notrace: build/run_%_notrace_0.1/default-verilator/$(TOP_EXECUTABLE_NAME)

# Build targets for vanilla notrace configuration
BUILD_TARGETS_NOTRACE = $(patsubst %,build/run_%_notrace_0.1/default-verilator/$(TOP_EXECUTABLE_NAME), $(TARGET_NAMES))

$(BUILD_TARGETS_NOTRACE): build/run_%_notrace_0.1/default-verilator/$(TOP_EXECUTABLE_NAME): generated/out/%.sv generated/out/%.sv.log run_%_notrace.core
	rm -f fusesoc.conf
	fusesoc library add run_$*_notrace .
	fusesoc run --build run_$*_notrace --make_options="-j$(THREADS)"
	cp $<.log $@.log

# Directories needed for generated files
generated/out:
	mkdir -p $@

# Clean up build and generated files
.PHONY: clean
clean:
	rm -rf build generated
