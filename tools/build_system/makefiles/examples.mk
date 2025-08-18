# Examples Makefile
# Build all example applications

# Example directories
BASIC_GPIO_DIR := $(EXAMPLES_DIR)/basic_gpio
ADC_PWM_CONTROL_DIR := $(EXAMPLES_DIR)/adc_pwm_control
UART_COMMUNICATION_DIR := $(EXAMPLES_DIR)/uart_communication

# Example source files
BASIC_GPIO_SOURCES := $(BASIC_GPIO_DIR)/main.c
ADC_PWM_CONTROL_SOURCES := $(ADC_PWM_CONTROL_DIR)/main.c
UART_COMMUNICATION_SOURCES := $(UART_COMMUNICATION_DIR)/main.c

# Example object files
BASIC_GPIO_OBJECTS := $(patsubst %.c,$(OBJ_DIR)/%.o,$(notdir $(BASIC_GPIO_SOURCES)))
ADC_PWM_CONTROL_OBJECTS := $(patsubst %.c,$(OBJ_DIR)/%.o,$(notdir $(ADC_PWM_CONTROL_SOURCES)))
UART_COMMUNICATION_OBJECTS := $(patsubst %.c,$(OBJ_DIR)/%.o,$(notdir $(UART_COMMUNICATION_SOURCES)))

# Example executables
BASIC_GPIO_TARGET := $(BIN_DIR)/basic_gpio
ADC_PWM_CONTROL_TARGET := $(BIN_DIR)/adc_pwm_control
UART_COMMUNICATION_TARGET := $(BIN_DIR)/uart_communication

# All examples
ALL_EXAMPLES := $(BASIC_GPIO_TARGET) $(ADC_PWM_CONTROL_TARGET) $(UART_COMMUNICATION_TARGET)

# Default target - build all examples
.PHONY: all
all: $(ALL_EXAMPLES)

# Basic GPIO example
$(BASIC_GPIO_TARGET): $(OBJ_DIR)/basic_gpio_main.o $(LIB_DIR)/lib$(PROJECT_NAME).a
ifeq ($(TARGET_PLATFORM),STM32)
	$(eval $(call create_stm32_executable,$(BASIC_GPIO_TARGET),$(OBJ_DIR)/basic_gpio_main.o))
else ifeq ($(TARGET_PLATFORM),TI_C2000)
	$(eval $(call create_c2000_executable,$(BASIC_GPIO_TARGET),$(OBJ_DIR)/basic_gpio_main.o))
endif

$(OBJ_DIR)/basic_gpio_main.o: $(BASIC_GPIO_DIR)/main.c
	@echo "Compiling basic GPIO example: $<"
	$(CC) $(CFLAGS) $(INCLUDES) $(PLATFORM_DEFINES) -c $< -o $@

# ADC PWM Control example
$(ADC_PWM_CONTROL_TARGET): $(OBJ_DIR)/adc_pwm_control_main.o $(LIB_DIR)/lib$(PROJECT_NAME).a
ifeq ($(TARGET_PLATFORM),STM32)
	$(eval $(call create_stm32_executable,$(ADC_PWM_CONTROL_TARGET),$(OBJ_DIR)/adc_pwm_control_main.o))
else ifeq ($(TARGET_PLATFORM),TI_C2000)
	$(eval $(call create_c2000_executable,$(ADC_PWM_CONTROL_TARGET),$(OBJ_DIR)/adc_pwm_control_main.o))
endif

$(OBJ_DIR)/adc_pwm_control_main.o: $(ADC_PWM_CONTROL_DIR)/main.c
	@echo "Compiling ADC PWM control example: $<"
	$(CC) $(CFLAGS) $(INCLUDES) $(PLATFORM_DEFINES) -c $< -o $@

# UART Communication example
$(UART_COMMUNICATION_TARGET): $(OBJ_DIR)/uart_communication_main.o $(LIB_DIR)/lib$(PROJECT_NAME).a
ifeq ($(TARGET_PLATFORM),STM32)
	$(eval $(call create_stm32_executable,$(UART_COMMUNICATION_TARGET),$(OBJ_DIR)/uart_communication_main.o))
else ifeq ($(TARGET_PLATFORM),TI_C2000)
	$(eval $(call create_c2000_executable,$(UART_COMMUNICATION_TARGET),$(OBJ_DIR)/uart_communication_main.o))
endif

$(OBJ_DIR)/uart_communication_main.o: $(UART_COMMUNICATION_DIR)/main.c
	@echo "Compiling UART communication example: $<"
	$(CC) $(CFLAGS) $(INCLUDES) $(PLATFORM_DEFINES) -c $< -o $@

# Platform-specific dependencies
ifeq ($(TARGET_PLATFORM),STM32)
$(ALL_EXAMPLES): $(LIB_DIR)/libstm32_hal.a $(OBJ_DIR)/system_$(shell echo $(MCU_FAMILY) | tr A-Z a-z).o $(OBJ_DIR)/startup_$(shell echo $(TARGET_MCU) | tr A-Z a-z).o
endif

# Clean examples
.PHONY: clean_examples
clean_examples:
	@echo "Cleaning example objects and binaries..."
	@rm -f $(OBJ_DIR)/basic_gpio_main.o
	@rm -f $(OBJ_DIR)/adc_pwm_control_main.o
	@rm -f $(OBJ_DIR)/uart_communication_main.o
	@rm -f $(BASIC_GPIO_TARGET)*
	@rm -f $(ADC_PWM_CONTROL_TARGET)*
	@rm -f $(UART_COMMUNICATION_TARGET)*

# Individual example targets
.PHONY: basic_gpio
basic_gpio: $(BASIC_GPIO_TARGET)

.PHONY: adc_pwm_control
adc_pwm_control: $(ADC_PWM_CONTROL_TARGET)

.PHONY: uart_communication
uart_communication: $(UART_COMMUNICATION_TARGET)

# Help for examples
.PHONY: examples_help
examples_help:
	@echo "Examples Makefile"
	@echo "================="
	@echo ""
	@echo "Targets:"
	@echo "  all                 Build all examples"
	@echo "  basic_gpio          Build basic GPIO example"
	@echo "  adc_pwm_control     Build ADC PWM control example"
	@echo "  uart_communication Build UART communication example"
	@echo "  clean_examples      Clean example build artifacts"
	@echo "  examples_help       Show this help"
	@echo ""
	@echo "Examples:"
	@echo "  make -f makefiles/examples.mk all TARGET_PLATFORM=STM32"
	@echo "  make -f makefiles/examples.mk basic_gpio TARGET_PLATFORM=TI_C2000"

# Show example configuration
.PHONY: examples_info
examples_info:
	@echo "Examples Configuration:"
	@echo "======================"
	@echo "EXAMPLES_DIR: $(EXAMPLES_DIR)"
	@echo "Target Platform: $(TARGET_PLATFORM)"
	@echo "Examples to build:"
	@echo "  - Basic GPIO: $(BASIC_GPIO_TARGET)"
	@echo "  - ADC PWM Control: $(ADC_PWM_CONTROL_TARGET)"
	@echo "  - UART Communication: $(UART_COMMUNICATION_TARGET)"
