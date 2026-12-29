CROSS ?= aarch64-elf-

AS      = $(CROSS)as
CXX     = $(CROSS)g++
LD      = $(CROSS)ld
OBJDUMP = $(CROSS)objdump

ASFLAGS  = -g
CXXFLAGS = -g -ffreestanding -fno-exceptions -fno-rtti -fno-stack-protector -Wall -Wextra -MMD -MP
LDFLAGS  = -T link.ld

BUILD   = build
TARGET  = $(BUILD)/kernel.elf
OBJS    = $(BUILD)/boot/boot.o $(BUILD)/kernel/kernel.o $(BUILD)/uart/uart.o $(BUILD)/vector_table/vector_table.o \
			$(BUILD)/exceptions/exceptions.o $(BUILD)/mmu/mmu.o $(BUILD)/process/scheduler.o $(BUILD)/utils/mem.o $(BUILD)/utils/circular_queue.o

CLANG_FORMAT ?= clang-format
FORMAT_SRCS   = $(shell find . -path ./$(BUILD) -prune -o \
                  \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' \) -print)

all: $(TARGET)

$(TARGET): $(OBJS) link.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

$(BUILD)/%.o: %.S
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

run: $(TARGET)
	qemu-system-aarch64 \
		-M virt \
		-cpu cortex-a53 \
		-nographic \
		-kernel $(TARGET) \
		-semihosting

dump: $(TARGET)
	$(OBJDUMP) -d $(TARGET)

clean:
	rm -rf $(BUILD)
gdb: $(TARGET)
	qemu-system-aarch64 \
		-M virt \
		-cpu cortex-a53 \
		-nographic \
		-kernel $(TARGET) \
		-S -gdb tcp::1234

format:
	$(CLANG_FORMAT) -i $(FORMAT_SRCS)

.PHONY: all run dump clean gdb format

-include $(OBJS:.o=.d)