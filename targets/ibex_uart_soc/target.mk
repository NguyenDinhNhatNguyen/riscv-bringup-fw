# Example SoC of fpga-proto-kit (examples/ibex_uart_soc): Ibex RV32IMC, 64 KiB RAM at 0x0.
MARCH         := rv32imc_zicsr
MABI          := ilp32
TARGET_CFLAGS :=
# Board run: the RAM image is built into the bitstream (make bit FW=.../app.vmem in fpga-proto-kit),
# so loading = programming the FPGA. Put your programming command here, e.g. a Vivado batch script.
LOAD_CMD      ?=
PORT          ?=
BAUD          ?= 115200
TIMEOUT       ?= 30
