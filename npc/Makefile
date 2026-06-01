TOPNAME ?= top

# Always keep this include: root Makefile provides git_commit() macro.
include ../Makefile

VERILATOR ?= verilator
VERILATOR_FLAGS ?= --cc --exe --build -Wall -Wno-fatal --trace

NPC_HOME := $(abspath .)


VERILATOR_FLAGS += -CFLAGS "-I$(NPC_HOME)/csrc/include"
ifneq ($(CAPSTONE_INC),)
  VERILATOR_FLAGS += -CFLAGS "-I$(CAPSTONE_INC)"
endif
VERILATOR_FLAGS += -LDFLAGS "-ldl"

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

all: sim

$(AUTOCONF_H): config.mk
	@mkdir -p $(BUILD_DIR)
	awk -f scripts/gen-autoconf.awk $< > $@
ifneq ($(CAPSTONE_LIB),)
	@echo '#define CAPSTONE_LIB "$(CAPSTONE_LIB)"' >> $@
endif

$(SIM_BIN): $(VSRCS) $(CSRCS) $(AUTOCONF_H)
	@mkdir -p $(BUILD_DIR) $(CCACHE_DIR) $(CCACHE_TEMPDIR)
	$(VERILATOR) $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		--Mdir $(BUILD_DIR) \
		$(VSRCS) $(CSRCS)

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

.PHONY: all sim run wave clean
