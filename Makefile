TARGET := MAIN

OPT := -Og -g3

BUILD_DIR := build


# Every .c in src/ and its first-level folders (system/, drivers/, sensors/, ...)
# is built automatically; new files and new folders need no Makefile change.
SRC_DIRS  := src $(patsubst %/,%,$(sort $(dir $(wildcard src/*/))))
C_SOURCES := $(foreach d,$(SRC_DIRS),$(wildcard $(d)/*.c))

ASM_SOURCES := startup/startup_stm32h743xx.s

CC := arm-none-eabi-gcc
AS := arm-none-eabi-gcc -x assembler-with-cpp
CP := arm-none-eabi-objcopy
SZ := arm-none-eabi-size

CPU := -mcpu=cortex-m7

FPU := -mfpu=fpv5-sp-d16

FLOAT_ABI := -mfloat-abi=hard

MCU := $(CPU) -mthumb $(FPU) $(FLOAT_ABI)

LDSCRIPT := linker/linker.ld

LDFLAGS := $(MCU) -T$(LDSCRIPT) -nostartfiles \
					 -specs=nano.specs -specs=nosys.specs \
					 -Wl,--gc-sections \
					 -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref \
					 -Wl,--print-memory-usage

LIBS := -lc -lm

PROGRAMMER ?= "C:/Program Files/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_Programmer_CLI.exe"

C_DEFS = -DUSE_PWR_LDO_SUPPLY \
				 -DDATA_IN_D2_SRAM \
				 -DUSER_VECT_TAB_ADDRESS \
				 -DHSE_VALUE=8000000 \
				 -DSTM32H743xx

C_INCLUDES = -Ithird_party/CMSIS/Core \
						 -Ithird_party/CMSIS/Device \
						 $(addprefix -I,$(SRC_DIRS))

AS_DEFS := 
AS_INCLUDES :=

ASFLAGS := $(MCU) $(AS_DEFS) $(AS_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections

CFLAGS := $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall -Wextra -Wdouble-promotion -fdata-sections -ffunction-sections -MMD -MP \
					-std=gnu11

# Objects mirror the source tree (build/src/drivers/spi.o), so two files with
# the same name in different folders cannot overwrite each other.
OBJECTS := $(addprefix $(BUILD_DIR)/,$(C_SOURCES:.c=.o))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(ASM_SOURCES:.s=.o))

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin compile_commands.json

# compile_commands.json for clangd / IDEs: one entry per C file, using the
# exact compiler command make runs. Rewritten on every make (FORCE), so added,
# moved or deleted source files show up for clangd after the next build.
comma := ,
define db_entry
  {
    "directory": "$(CURDIR)",
    "file": "$(1)",
    "command": "$(CC) $(CFLAGS) -c $(1) -o $(BUILD_DIR)/$(1:.c=.o)"
  }
endef

compile_commands.json: Makefile FORCE
	$(file >$@,[)
	$(file >>$@,$(call db_entry,$(firstword $(C_SOURCES))))
	$(foreach s,$(wordlist 2,$(words $(C_SOURCES)),$(C_SOURCES)),$(file >>$@,$(comma)$(call db_entry,$(s))))
	$(file >>$@,])
	@echo "Generated $@"

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) $(LDSCRIPT) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) $(LIBS) -o $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf
	$(CP) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(CP) -O binary -S $< $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(@D)
	$(AS) $(ASFLAGS) -c $< -o $@

flash: $(BUILD_DIR)/$(TARGET).elf
	$(PROGRAMMER) -c port=SWD -w $< -v -rst

clean:
	rm -rf $(BUILD_DIR)

# Empty target that is never "up to date": anything depending on it is rebuilt
# on every make (used to keep compile_commands.json in sync with C_SOURCES).
FORCE:

.PHONY: all clean flash

-include $(OBJECTS:.o=.d)

