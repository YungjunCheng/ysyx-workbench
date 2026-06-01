# === ISA configuration ===
CONFIG_ISA_RV32     ?= y
CONFIG_M_EXTENSION  ?= y
CONFIG_A_EXTENSION  ?= n
CONFIG_C_EXTENSION  ?= n

# === memory configuration ===
CONFIG_PMEM_BASE    ?= 0x80000000
CONFIG_PMEM_SIZE    ?= 0x08000000

# === trace condition ===
CONFIG_ITRACE       ?= y
CONFIG_MTRACE       ?= y
CONFIG_FTRACE       ?= y
CONFIG_DIFFTEST     ?= n
CONFIG_DEVICE       ?= n
