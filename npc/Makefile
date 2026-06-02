TOPNAME ?= top

# 并行构建
MAKEFLAGS += -j$(shell nproc)

# Verbose 模式
V ?= 0
ifeq ($(V),0)
  Q = @
else
  Q =
endif

# Always keep this include: root Makefile provides git_commit() macro.
include ../Makefile

VERILATOR ?= verilator
VERILATOR_FLAGS ?= --cc --exe -Wall -Wno-fatal --trace

NPC_HOME := $(abspath .)

VERILATOR_FLAGS += -CFLAGS "-I$(NPC_HOME)/csrc/include"
ifneq ($(CAPSTONE_INC),)
  VERILATOR_FLAGS += -CFLAGS "-I$(CAPSTONE_INC)"
endif
VERILATOR_FLAGS += -LDFLAGS "-ldl"

# 头文件依赖追踪
VERILATOR_FLAGS += -CFLAGS "-MMD -MP"

BUILD_DIR := $(NPC_HOME)/build

# ---- 配置系统：config.mk → autoconf.h ----
-include config.mk
AUTOCONF_H := $(BUILD_DIR)/autoconf.h
VERILATOR_FLAGS += -CFLAGS "-include $(AUTOCONF_H)"

CCACHE_DIR ?= $(BUILD_DIR)/.ccache
CCACHE_TEMPDIR ?= $(BUILD_DIR)/.ccache-tmp
export CCACHE_DIR
export CCACHE_TEMPDIR

VSRCS := $(shell find $(NPC_HOME)/vsrc -type f \( -name "*.v" -o -name "*.sv" \))
CSRCS := $(shell find $(NPC_HOME)/csrc -type f \( -name "*.c" -o -name "*.cc" -o -name "*.cpp" \))

SIM_BIN := $(BUILD_DIR)/V$(TOPNAME)
WAVE ?= $(BUILD_DIR)/wave.vcd
ARGS ?=

.DEFAULT_GOAL := sim

# Verilog → C++（只在 .v 改动时执行）
VERILOG_GEN := $(BUILD_DIR)/V$(TOPNAME).cpp
$(VERILOG_GEN): $(VSRCS) $(CSRCS) $(AUTOCONF_H)
	$(Q)mkdir -p $(BUILD_DIR) $(CCACHE_DIR) $(CCACHE_TEMPDIR)
	$(Q)echo "[VERILOG->C++] $(TOPNAME)"
	$(Q)$(VERILATOR) $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		--Mdir $(BUILD_DIR) \
		$(VSRCS) $(CSRCS)

all: sim

$(AUTOCONF_H): config.mk
	$(Q)mkdir -p $(BUILD_DIR)
	$(Q)awk -f scripts/gen-autoconf.awk $< > $@
ifneq ($(CAPSTONE_LIB),)
	$(Q)echo '#define CAPSTONE_LIB "$(CAPSTONE_LIB)"' >> $@
endif

# C++ → 可执行文件（只在 .cpp 改动时执行）
$(SIM_BIN): $(VERILOG_GEN)
	$(Q)echo "[C++->ELF] $(TOPNAME)"
	$(Q)$(MAKE) -C $(BUILD_DIR) -f V$(TOPNAME).mk

sim: run

run: $(SIM_BIN)
	$(call git_commit, "sim RTL")
	$(SIM_BIN) $(ARGS) $(IMG)

wave: $(SIM_BIN)
	$(SIM_BIN)
	@echo "waveform path: $(WAVE)"
	@echo "if this file is missing, add tracing logic in csrc/main.cpp."

clean:
	rm -rf $(BUILD_DIR)

# 自动引入头文件依赖
-include $(BUILD_DIR)/*.d

help:
	@echo "NPC Simulator Usage:"
	@echo ""
	@echo "Targets:"
	@echo "  make sim     - Build and run simulation (default)"
	@echo "  make wave    - Build and generate waveform"
	@echo "  make clean   - Remove build directory"
	@echo "  make help    - Show this help"
	@echo ""
	@echo "Variables:"
	@echo "  IMG=<file>   - Load image file"
	@echo "  ARGS=<args>  - Pass arguments to simulator"
	@echo "  V=1          - Verbose output"

.PHONY: all sim run wave clean help
