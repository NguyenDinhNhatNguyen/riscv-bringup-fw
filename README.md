# riscv-bringup-fw

Bare-metal test apps for RISC-V cores, written once and built for any target: an FPGA prototype,
a virtual platform, or a new SoC. Every app prints the same result lines, so one script reads
results from a board UART, a simulator or a VP.

## Quick start (inside eda-env)

```bash
make APP=hello TARGET=ibex_uart_soc     # build/ibex_uart_soc/hello/app.{elf,bin,vmem,dis,map}
make all TARGET=ibex_uart_soc           # every app
make new NAME=dma_basic                 # apps/dma_basic/main.c from the template
make test                               # pytest for the tools
```

Run on the fpga-proto-kit example SoC in simulation:

```bash
make -C ../fpga-proto-kit sim FW=$PWD/build/ibex_uart_soc/hello/app.vmem
python3 tools/run.py cmd --log hello.log -- make -C ../fpga-proto-kit sim FW=$PWD/build/ibex_uart_soc/hello/app.vmem
```

On a board: set `PORT` and `LOAD_CMD` in `targets/<target>/target.mk` (or on the command line), then `make run APP=hello`.

## Result protocol (`lib/test.h`)

```
TEST <name> BEGIN target=<target>
CHECK <n> PASS|FAIL|SKIP <what>
TEST <name> RESULT PASS|FAIL <passed>/<total>
EXIT <code>
```

`tools/run.py parse *.log` turns any number of logs into one Markdown table. Exit code 0 means
every test passed; a log with no RESULT line counts as a failure.

## Targets

| Target | Core / ISA | Notes |
|---|---|---|
| `ibex_uart_soc` | Ibex, rv32imc | fpga-proto-kit example SoC. RAM image `.vmem` goes into the bitstream |
| `_template` | TBD | Copy for a new SoC. Include the SoC's generated register header instead of typing numbers |

A target is three things: `target.mk` (ISA, ABI, load command), `target.h` (RAM, UART, timer
addresses) and the shared linker template `bsp/link.ld.S` (vectors at RAM base, `_start` at +0x80,
stack at the top of RAM).

## Apps

| App | Checks |
|---|---|
| `hello` | console, `.data`/`.bss` start-up, multiply/divide, printf, LED register |
| `timer_irq` | machine timer interrupt through the vector table (skipped when the target has no timer) |
| `uart_echo` | UART receive, needs a person at the terminal |

## License

Apache License 2.0, see [LICENSE](LICENSE). Copyright 2026 Nguyễn Đình Nhật Nguyên.
