# Makefile for STM32F103C8T6 (Blue Pill) - Desktop Multi-function Gadget
# A versatile desktop companion: digital clock, games, sensor display, settings

# Toolchain
TOOLCHAIN  = arm-none-eabi-
CC         = $(TOOLCHAIN)gcc
AS         = $(TOOLCHAIN)gcc -x assembler-with-cpp
LD         = $(TOOLCHAIN)gcc
OBJCOPY    = $(TOOLCHAIN)objcopy
OBJDUMP    = $(TOOLCHAIN)objdump
SIZE       = $(TOOLCHAIN)size
GDB        = gdb-multiarch

# Project
PROJECT    = desktop-gadget
BUILD_DIR  = Objects

# Linker script
LDSCRIPT   = stm32f103c8t6.ld

# Device definition (F103C8 = medium density)
DEVICE_DEF = -DSTM32F10X_MD -DUSE_STDPERIPH_DRIVER

# Include paths
INCLUDES   = -I./Start
INCLUDES  += -I./Library
INCLUDES  += -I./User
INCLUDES  += -I./Hardware
INCLUDES  += -I./System
INCLUDES  += -I./App

# Source files: assembly (startup)
ASM_SRCS   = ./Start/startup_stm32f10x_md.s

# Source files: C
C_SRCS     = $(filter-out ./Start/core_cm3.c, $(wildcard ./Start/*.c))
C_SRCS    += $(wildcard ./Library/*.c)
C_SRCS    += $(wildcard ./User/*.c)
C_SRCS    += $(wildcard ./Hardware/*.c)
C_SRCS    += $(wildcard ./System/*.c)
C_SRCS    += $(wildcard ./App/*.c)

# Object files
ASM_OBJS   = $(BUILD_DIR)/startup_stm32f10x_md.o
C_OBJS     = $(patsubst ./%.c, $(BUILD_DIR)/%.o, $(C_SRCS))

# CPU flags (Cortex-M3)
CPU_FLAGS  = -mcpu=cortex-m3 -mthumb

# Compilation flags
CFLAGS     = $(CPU_FLAGS) $(DEVICE_DEF) $(INCLUDES)
CFLAGS    += -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare
CFLAGS    += -O2 -ffunction-sections -fdata-sections
CFLAGS    += -g -gdwarf-2 -std=c99

# Assembly flags
ASFLAGS    = $(CPU_FLAGS) $(DEVICE_DEF) $(INCLUDES)
ASFLAGS   += -g

# Linker flags
LDFLAGS    = $(CPU_FLAGS) -T$(LDSCRIPT)
LDFLAGS   += -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map
LDFLAGS   += -Wl,--print-memory-usage
LDFLAGS   += -specs=nano.specs -specs=nosys.specs
LDFLAGS   += -lm

#===============================================================================
# Targets
#===============================================================================

.PHONY: all clean flash size

all: $(BUILD_DIR)/$(PROJECT).elf $(BUILD_DIR)/$(PROJECT).bin $(BUILD_DIR)/$(PROJECT).hex size

# Create build directory and subdirectories
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)
	@mkdir -p $(BUILD_DIR)/Start $(BUILD_DIR)/Library $(BUILD_DIR)/User
	@mkdir -p $(BUILD_DIR)/Hardware $(BUILD_DIR)/System $(BUILD_DIR)/App

# Assembly -> object
$(BUILD_DIR)/startup_stm32f10x_md.o: $(ASM_SRCS) | $(BUILD_DIR)
	$(AS) $(ASFLAGS) -c $< -o $@

# C files -> object (with subdirectory structure preserved)
$(BUILD_DIR)/%.o: ./%.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Link
$(BUILD_DIR)/$(PROJECT).elf: $(ASM_OBJS) $(C_OBJS)
	$(LD) $(LDFLAGS) $^ -o $@
	$(OBJDUMP) -d $@ > $(BUILD_DIR)/$(PROJECT).lst

# Binary outputs
$(BUILD_DIR)/$(PROJECT).bin: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/$(PROJECT).hex: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJCOPY) -O ihex $< $@

# Size
size: $(BUILD_DIR)/$(PROJECT).elf
	$(SIZE) $<

# Flash via OpenOCD (ST-Link)
flash: $(BUILD_DIR)/$(PROJECT).elf
	openocd -f interface/stlink.cfg \
	        -f target/stm32f1x.cfg \
	        -c "program $(BUILD_DIR)/$(PROJECT).elf verify reset exit"

# Debug with GDB
debug: $(BUILD_DIR)/$(PROJECT).elf
	@echo "1) Start OpenOCD: openocd -f interface/stlink.cfg -f target/stm32f1x.cfg"
	@echo "2) Connect: $(GDB) -ex 'target extended-remote localhost:3333' $(BUILD_DIR)/$(PROJECT).elf"

# Clean
clean:
	rm -rf $(BUILD_DIR)
