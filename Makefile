# Define toolchain variables
CC 		= aarch64-linux-gnu-gcc
LD      = aarch64-linux-gnu-ld
OBJCOPY = aarch64-linux-gnu-objcopy
LDFLAGS = -T linker.ld

# Build Mode: Default to debug unless specified (e.g., make MODE=release)
MODE ?= debug

# Flags based on Build Mode
ifeq ($(MODE), release)
    # Release Mode: Maximum Optimization, No Debug Symbols
    CFLAGS = -Wall -O3 -ffreestanding -nostdlib -nostartfiles -mcpu=cortex-a53 -I$(SRC_DIR)
else
    # Debug Mode: No Optimization, Full DWARF Debug Symbols (-g)
    CFLAGS = -Wall -O0 -g -ffreestanding -nostdlib -nostartfiles -mcpu=cortex-a53 -I$(SRC_DIR)
endif

# Directories
SRC_DIR  = src
OBJ_DIR   = obj/$(MODE)
BUILD_DIR = build/$(MODE)

# Target Binary Names
TARGET_ELF = $(BUILD_DIR)/kernel8.elf
TARGET_IMG = $(BUILD_DIR)/kernel8.img

# Source Files
ASM_SRCS := $(shell find $(SRC_DIR) -type f -name '*.s')
C_SRCS   := $(shell find $(SRC_DIR) -type f -name '*.c')

# Object Files (.s -> .o, .c -> .o)
OBJ := $(patsubst %.s,$(OBJ_DIR)/%.o,$(notdir $(ASM_SRCS))) \
       $(patsubst %.c,$(OBJ_DIR)/%.o,$(notdir $(C_SRCS)))
	   
vpath %.c $(sort $(dir $(C_SRCS)))
vpath %.s $(sort $(dir $(ASM_SRCS)))

all: $(TARGET_IMG)

# Ensure the build and obj directory exists before compiling
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Assemble Assembly (.s) files
$(OBJ_DIR)/%.o: %.s | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
    
# Compile each .c file into a .o object file
$(OBJ_DIR)/%.o: %.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Link all object files into an ELF binary
$(TARGET_ELF): $(OBJ) linker.ld | $(BUILD_DIR)
	$(LD) $(LDFLAGS) $(OBJ) -o $@

# Strip ELF headers to create raw flat binary image for Raspberry Pi / QEMU
$(TARGET_IMG): $(TARGET_ELF)
	$(OBJCOPY) -O binary $< $@

# --- Quick Command Targets ---

# Explicit Release Build Target
release:
	$(MAKE) MODE=release

# QEMU Execution Targets
run: $(TARGET_IMG)
	qemu-system-aarch64 -M raspi3b -kernel $(TARGET_IMG) -serial null -serial stdio

debug:
	$(MAKE) MODE=debug
	# two serial for uart0 and uart1 output
	qemu-system-aarch64 -M raspi3b \
    -kernel build/debug/kernel8.elf \
	-S -gdb tcp::1234 \
	-serial stdio \
    #-serial telnet:127.0.0.1:4222,server,nowait
	
clean:
	rm -rf obj build

.PHONY: all run debug clean