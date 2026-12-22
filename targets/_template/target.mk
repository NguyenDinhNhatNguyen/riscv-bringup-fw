# ISA string and ABI of your core, e.g. rv32imc_zicsr / ilp32, rv64imac_zicsr / lp64
MARCH         := TBD
MABI          := TBD
TARGET_CFLAGS :=
# Command that loads app.elf/app.bin on the board (openocd, xsdb, a boot-UART script...).
# Written by you for your setup; tools/run.py runs it as given, without a shell.
LOAD_CMD      ?=
PORT          ?=
BAUD          ?= 115200
TIMEOUT       ?= 30
