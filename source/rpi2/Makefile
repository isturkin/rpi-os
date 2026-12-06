# C-ядро для Raspberry Pi 2 Model B (BCM2836, ARMv7)
#
# -marm                    — прошивка запускает kernel7.img в ARM-состоянии (не Thumb)
# -mcpu=cortex-a7          — ядро BCM2836
# -ffreestanding, -fno-builtin — у нас нет libc, gcc не должен вставлять её вызовы
# -fno-unwind-tables       — не генерировать таблицы раскрутки стека (нужны только C++/backtrace)

ARMGNU ?= arm-none-eabi

CFLAGS  = -mcpu=cortex-a7 -marm -ffreestanding -fno-builtin -fno-unwind-tables \
          -std=c11 -O2 -Wall -Wextra
ASFLAGS = -mcpu=cortex-a7 -marm

BUILD = build/

# boot.o первым: линкер-скрипт кладёт .text boot.s в начало образа
OBJS = $(BUILD)boot.o $(BUILD)kmain.o $(BUILD)fb.o $(BUILD)font.o

all: kernel7.img kernel.list

kernel7.img: $(BUILD)kernel.elf
	$(ARMGNU)-objcopy $(BUILD)kernel.elf -O binary kernel7.img

kernel.list: $(BUILD)kernel.elf
	$(ARMGNU)-objdump -d $(BUILD)kernel.elf > kernel.list

$(BUILD)kernel.elf: $(OBJS) kernel.ld
	$(ARMGNU)-ld -T kernel.ld -o $@ $(OBJS)

$(BUILD)%.o: %.c | $(BUILD)
	$(ARMGNU)-gcc $(CFLAGS) -c $< -o $@

$(BUILD)%.o: %.s | $(BUILD)
	$(ARMGNU)-gcc $(ASFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD) kernel7.img kernel.list

.PHONY: all clean
