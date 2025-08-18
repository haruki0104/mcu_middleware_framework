# STM32 Platform-specific Makefile Configuration
# ARM Cortex-M toolchain and STM32 HAL configuration

# Default toolchain paths
ARM_TOOLCHAIN_PATH ?= /usr/bin
STM32CUBE_HAL_PATH ?= /opt/STM32Cube/Repository/STM32Cube_FW_G4_V1.5.0

# Default MCU if not specified
TARGET_MCU ?= STM32G474xx

# Toolchain configuration
CC := $(ARM_TOOLCHAIN_PATH)/arm-none-eabi-gcc
CXX := $(ARM_TOOLCHAIN_PATH)/arm-none-eabi-g++
AS := $(ARM_TOOLCHAIN_PATH)/arm-none-eabi-gcc
AR := $(ARM_TOOLCHAIN_PATH)/arm-none-eabi-ar
OBJCOPY := $(ARM_TOOLCHAIN_PATH)/arm-none-eabi-objcopy
OBJDUMP := $(ARM_TOOLCHAIN_PATH)/arm-none-eabi-objdump
SIZE := $(ARM_TOOLCHAIN_PATH)/arm-none-eabi-size

# MCU-specific configuration
ifeq ($(TARGET_MCU),STM32G474xx)
MCU_FAMILY := STM32G4xx
MCU_DEFINE := STM32G474xx
CPU_FLAGS := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
MCU_LINKER_SCRIPT := ../linker_scripts/STM32G474RETx_FLASH.ld
HAL_DRIVER_PATH := $(STM32CUBE_HAL_PATH)/Drivers/STM32G4xx_HAL_Driver
CMSIS_DEVICE_PATH := $(STM32CUBE_HAL_PATH)/Drivers/CMSIS/Device/ST/STM32G4xx
CMSIS_CORE_PATH := $(STM32CUBE_HAL_PATH)/Drivers/CMSIS/Include
else ifeq ($(TARGET_MCU),STM32F407xx)
MCU_FAMILY := STM32F4xx
MCU_DEFINE := STM32F407xx
CPU_FLAGS := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
MCU_LINKER_SCRIPT := ../linker_scripts/STM32F407VGTx_FLASH.ld
HAL_DRIVER_PATH := $(STM32CUBE_HAL_PATH)/Drivers/STM32F4xx_HAL_Driver
CMSIS_DEVICE_PATH := $(STM32CUBE_HAL_PATH)/Drivers/CMSIS/Device/ST/STM32F4xx
CMSIS_CORE_PATH := $(STM32CUBE_HAL_PATH)/Drivers/CMSIS/Include
else
$(error Unsupported STM32 MCU: $(TARGET_MCU))
endif

# STM32 HAL includes
STM32_INCLUDES := -I$(HAL_DRIVER_PATH)/Inc
STM32_INCLUDES += -I$(HAL_DRIVER_PATH)/Inc/Legacy
STM32_INCLUDES += -I$(CMSIS_DEVICE_PATH)/Include
STM32_INCLUDES += -I$(CMSIS_CORE_PATH)

# Add STM32 includes to global includes
INCLUDES += $(STM32_INCLUDES)

# Compiler flags
CFLAGS := $(CPU_FLAGS)
CFLAGS += -Wall -Wextra -Wpedantic
CFLAGS += -Wno-unused-parameter
CFLAGS += -Wno-missing-field-initializers
CFLAGS += -fdata-sections -ffunction-sections
CFLAGS += -fno-strict-aliasing -fno-builtin-printf
CFLAGS += -std=c99

# Debug/Release specific flags
ifeq ($(BUILD_TYPE),Debug)
CFLAGS += -Og -g3 -ggdb
else
CFLAGS += -Os -g0
endif

# Platform-specific defines
PLATFORM_DEFINES := -D$(MCU_DEFINE)
PLATFORM_DEFINES += -DUSE_HAL_DRIVER
PLATFORM_DEFINES += -DCURRENT_PLATFORM=PLATFORM_STM32

ifeq ($(BUILD_TYPE),Debug)
PLATFORM_DEFINES += -DDEBUG -DUSE_FULL_ASSERT
endif

# Linker flags
LDFLAGS := $(CPU_FLAGS)
LDFLAGS += -T$(MCU_LINKER_SCRIPT)
LDFLAGS += --specs=nosys.specs --specs=nano.specs
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -Wl,--print-memory-usage
LDFLAGS += -Wl,-Map=$(BIN_DIR)/$(PROJECT_NAME).map,--cref
LDFLAGS += -Wl,--no-warn-rwx-segments

# STM32 HAL library sources (only if HAL path exists)
ifneq (,$(wildcard $(HAL_DRIVER_PATH)))
HAL_SOURCES := $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_cortex.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_rcc.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_rcc_ex.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_flash.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_flash_ex.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_gpio.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_dma.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_dma_ex.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_pwr.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_pwr_ex.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_uart.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_uart_ex.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_spi.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_spi_ex.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_i2c.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_i2c_ex.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_adc.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_adc_ex.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_tim.c)
HAL_SOURCES += $(wildcard $(HAL_DRIVER_PATH)/Src/stm32$(shell echo $(MCU_FAMILY) | tr A-Z a-z)_hal_tim_ex.c)

# Filter out empty entries
HAL_SOURCES := $(filter-out,$(HAL_SOURCES))

# HAL library object files
HAL_OBJECTS := $(patsubst %.c,$(OBJ_DIR)/hal_%.o,$(notdir $(HAL_SOURCES)))
else
$(warning STM32 HAL Driver path not found: $(HAL_DRIVER_PATH))
$(warning HAL library will not be built. Please check STM32CUBE_HAL_PATH)
HAL_SOURCES :=
HAL_OBJECTS :=
endif

# System initialization sources
SYSTEM_SOURCES := $(CMSIS_DEVICE_PATH)/Source/Templates/system_$(shell echo $(MCU_FAMILY) | tr A-Z a-z).c

# Startup assembly file
ifeq ($(TARGET_MCU),STM32G474xx)
STARTUP_ASM := $(CMSIS_DEVICE_PATH)/Source/Templates/gcc/startup_stm32g474xx.s
else ifeq ($(TARGET_MCU),STM32F407xx)
STARTUP_ASM := $(CMSIS_DEVICE_PATH)/Source/Templates/gcc/startup_stm32f407xx.s
endif

# STM32 HAL library target
$(LIB_DIR)/libstm32_hal.a: $(HAL_OBJECTS)
	@echo "Creating STM32 HAL library: $@"
	$(AR) rcs $@ $^

# HAL object file compilation rules - using wildcard pattern
$(OBJ_DIR)/hal_stm32%.o: $(HAL_DRIVER_PATH)/Src/stm32%.c
	@echo "Compiling STM32 HAL: $<"
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) $(PLATFORM_DEFINES) -c $< -o $@

# System object files
$(OBJ_DIR)/system_$(shell echo $(MCU_FAMILY) | tr A-Z a-z).o: $(SYSTEM_SOURCES)
	@echo "Compiling system file: $<"
	$(CC) $(CFLAGS) $(INCLUDES) $(PLATFORM_DEFINES) -c $< -o $@

# Startup object files
$(OBJ_DIR)/startup_$(shell echo $(TARGET_MCU) | tr A-Z a-z).o: $(STARTUP_ASM)
	@echo "Assembling startup file: $<"
	$(AS) $(CPU_FLAGS) -c $< -o $@

# Function to create STM32 executable
define create_stm32_executable
ifneq ($(HAL_OBJECTS),)
$(1): $(2) $(LIB_DIR)/lib$(PROJECT_NAME).a $(LIB_DIR)/libstm32_hal.a $(OBJ_DIR)/system_$(shell echo $(MCU_FAMILY) | tr A-Z a-z).o $(OBJ_DIR)/startup_$(shell echo $(TARGET_MCU) | tr A-Z a-z).o
	@echo "Linking STM32 executable with HAL: $$@"
	$(CC) $(LDFLAGS) $$^ -L$(LIB_DIR) -l$(PROJECT_NAME) -lstm32_hal -lc -lm -lnosys -o $$@
else
$(1): $(2) $(LIB_DIR)/lib$(PROJECT_NAME).a
	@echo "Linking STM32 executable (no HAL): $$@"
	$(CC) $(LDFLAGS) $$^ -L$(LIB_DIR) -l$(PROJECT_NAME) -lc -lm -lnosys -o $$@
endif
	
	@echo "Generating HEX file: $$@.hex"
	$(OBJCOPY) -O ihex $$@ $$@.hex
	
	@echo "Generating BIN file: $$@.bin"
	$(OBJCOPY) -O binary $$@ $$@.bin
	
	@echo "Size information:"
	$(SIZE) $$@
endef

# Additional targets for STM32
.PHONY: stm32_hal
stm32_hal: directories $(LIB_DIR)/libstm32_hal.a

# Show STM32 configuration
.PHONY: stm32_info
stm32_info:
	@echo "STM32 Configuration:"
	@echo "==================="
	@echo "TARGET_MCU: $(TARGET_MCU)"
	@echo "MCU_FAMILY: $(MCU_FAMILY)"
	@echo "CPU_FLAGS: $(CPU_FLAGS)"
	@echo "ARM_TOOLCHAIN_PATH: $(ARM_TOOLCHAIN_PATH)"
	@echo "STM32CUBE_HAL_PATH: $(STM32CUBE_HAL_PATH)"
	@echo "HAL_DRIVER_PATH: $(HAL_DRIVER_PATH)"
	@echo "CMSIS_DEVICE_PATH: $(CMSIS_DEVICE_PATH)"
	@echo "CMSIS_CORE_PATH: $(CMSIS_CORE_PATH)"
	@echo "MCU_LINKER_SCRIPT: $(MCU_LINKER_SCRIPT)"
