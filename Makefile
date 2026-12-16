TARGET      := usd_firmware

USD_DIR       := usd
CMSIS_DIR     := CMSIS
FREERTOS_DIR  := FreeRTOS-Kernel

CMSIS_CORE_INC    := $(CMSIS_DIR)/Include
CMSIS_DEVICE_INC  := $(CMSIS_DIR)/Device/ST/STM32F4xx/Include
CMSIS_DEVICE_SRC  := $(CMSIS_DIR)/Device/ST/STM32F4xx/Source/Templates

FREERTOS_INC       := $(FREERTOS_DIR)/include
FREERTOS_PORT_DIR  := $(FREERTOS_DIR)/portable/GCC/ARM_CM4F
FREERTOS_MEMMANG   := $(FREERTOS_DIR)/portable/MemMang

BUILD_DIR   := build

PREFIX  := arm-none-eabi-
CC      := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
OBJDUMP := $(PREFIX)objdump
SIZE    := $(PREFIX)size
GDB     := $(PREFIX)gdb

MCU_FLAGS := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

C_SOURCES := main.c startup.c
C_SOURCES += $(filter-out $(USD_DIR)/test_%.c, $(wildcard $(USD_DIR)/*.c))
C_SOURCES += $(wildcard $(CMSIS_DEVICE_SRC)/system_stm32f4xx.c)
C_SOURCES += $(wildcard $(FREERTOS_DIR)/*.c)
C_SOURCES += $(wildcard $(FREERTOS_PORT_DIR)/*.c)
C_SOURCES += $(wildcard $(FREERTOS_MEMMANG)/heap_4.c)

OBJECTS := $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))

C_INCLUDES := \
    -I. \
    -I$(USD_DIR) \
    -I$(CMSIS_CORE_INC) \
    -I$(CMSIS_DEVICE_INC) \
    -I$(FREERTOS_INC) \
    -I$(FREERTOS_PORT_DIR)

C_DEFS := -DSTM32F407xx -DHSE_VALUE=8000000UL

OPT      ?= -O2
CFLAGS   := $(MCU_FLAGS) $(C_DEFS) $(C_INCLUDES) $(OPT) \
            -std=c11 -Wall -Wextra -ffunction-sections -fdata-sections \
            -fstack-usage -g3 -MMD -MP

LDSCRIPT := linker_script.ld
LDFLAGS  := $(MCU_FLAGS) -specs=rdimon.specs -u _printf_float -lc -lrdimon \
            -T$(LDSCRIPT) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map \
            -Wl,--gc-sections -Wl,--print-memory-usage

.PHONY: all clean flash size

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin size

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) $(LDSCRIPT) | $(BUILD_DIR)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O binary -S $< $@

size: $(BUILD_DIR)/$(TARGET).elf
	$(SIZE) $<

flash: $(BUILD_DIR)/$(TARGET).elf
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
	        -c "program $< verify reset exit"

clean:
	rmdir /s /q $(BUILD_DIR) 2>nul || exit 0

-include $(OBJECTS:.o=.d)
