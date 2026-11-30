CROSS ?= aarch64-elf-

AS      = $(CROSS)as
CXX     = $(CROSS)g++
LD      = $(CROSS)ld
OBJDUMP = $(CROSS)objdump

ASFLAGS  = -g
CXXFLAGS = -g -ffreestanding -fno-exceptions -fno-rtti -fno-stack-protector -Wall -Wextra
LDFLAGS  = -T link.ld

TARGET  = kernel.elf
OBJS    = boot.o kernel.o

all: $(TARGET)

$(TARGET): $(OBJS) link.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

%.o: %.S
	$(AS) $(ASFLAGS) -o $@ $<

%.o: %.cpp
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
	rm -f $(OBJS) $(TARGET)
gdb: $(TARGET)
	qemu-system-aarch64 \
		-M virt \
		-cpu cortex-a53 \
		-nographic \
		-kernel $(TARGET) \
		-S -gdb tcp::1234

.PHONY: all run dump clean