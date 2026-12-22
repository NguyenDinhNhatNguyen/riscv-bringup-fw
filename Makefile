# riscv-bringup-fw: one bare-metal app, many targets (FPGA SoC, virtual platform, ...).
#   make APP=hello TARGET=ibex_uart_soc        build build/<target>/<app>/app.{elf,bin,vmem,dis}
#   make all TARGET=ibex_uart_soc              build every app in apps/
#   make new NAME=my_test                      new app from apps/_template
#   make run APP=hello TARGET=ibex_uart_soc    load and read the result (LOAD_CMD, PORT from target.mk)
#   make test                                  pytest for the tools

SHELL   := bash
ROOT    := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
PYTHON  ?= python3
CROSS   ?= riscv-none-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
TARGET  ?= ibex_uart_soc
APP     ?= hello
TDIR    := $(ROOT)/targets/$(TARGET)

include $(TDIR)/target.mk

OUT     := $(ROOT)/build/$(TARGET)/$(APP)
APPS    := $(filter-out _template,$(notdir $(wildcard $(ROOT)/apps/*)))
SRCS    := $(wildcard $(ROOT)/apps/$(APP)/*.c) $(wildcard $(ROOT)/bsp/*.c) $(ROOT)/bsp/startup.S
CFLAGS  := -march=$(MARCH) -mabi=$(MABI) -Os -g -ffreestanding -fno-builtin -nostdlib -nostartfiles \
           -ffunction-sections -fdata-sections -Wall -Wextra -Werror \
           -I$(TDIR) -I$(ROOT)/bsp -I$(ROOT)/lib $(TARGET_CFLAGS)
# One RAM holds code and data, so the single RWX segment is intended.
LDFLAGS := -Wl,--gc-sections -Wl,--no-warn-rwx-segments -Wl,-Map,$(OUT)/app.map -T $(OUT)/link.ld -lgcc

.PHONY: app all new run test clean
app: $(OUT)/app.elf

# C headers write 0x80000000u; the linker wants the number without the suffix.
$(OUT)/link.ld: $(ROOT)/bsp/link.ld.S $(TDIR)/target.h | $(OUT)
	$(CC) -E -P -x c -I$(TDIR) $(TARGET_CFLAGS) $< | sed -E 's/\b(0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]+\b/\1/g' > $@

$(OUT)/app.elf: $(SRCS) $(OUT)/link.ld $(wildcard $(ROOT)/bsp/*.h $(ROOT)/lib/*.h $(TDIR)/*.h) | $(OUT)
	@test -d $(ROOT)/apps/$(APP) || { echo "no app '$(APP)' in apps/"; exit 1; }
	$(CC) $(CFLAGS) $(SRCS) $(LDFLAGS) -o $@
	$(OBJCOPY) -O binary $@ $(OUT)/app.bin
	$(PYTHON) $(ROOT)/tools/bin2vmem.py $(OUT)/app.bin $(OUT)/app.vmem
	$(OBJDUMP) -d -S $@ > $(OUT)/app.dis
	@$(CROSS)size $@

$(OUT):
	@mkdir -p $@

all:
	@for a in $(APPS); do $(MAKE) --no-print-directory app APP=$$a TARGET=$(TARGET) || exit 1; done

new:
	$(PYTHON) $(ROOT)/tools/new_app.py $(NAME)

run: app
	$(PYTHON) $(ROOT)/tools/run.py serial --port "$(PORT)" --baud $(BAUD) --timeout $(TIMEOUT) \
	    --log $(OUT)/run.log --load-cmd "$(LOAD_CMD)"

test:
	$(PYTHON) -m pytest -q $(ROOT)/tests

clean:
	rm -rf $(ROOT)/build
