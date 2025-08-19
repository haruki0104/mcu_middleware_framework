# MCU Middleware Framework Makefile
# Cross-platform build system for STM32 and TI C2000 platforms
# Version 1.0.0

# Project configuration
PROJECT_NAME := mcu_middleware
VERSION := 1.0.0

# Build directories
BUILD_BASE_DIR := ../../build

# Core source files
CORE_SOURCES := $(CORE_DIR)/hal.c

# Source directories (relative to project root)
PROJECT_ROOT := ../..
CORE_DIR := $(PROJECT_ROOT)/core
PLATFORMS_DIR := $(PROJECT_ROOT)/platforms
EXAMPLES_DIR := $(PROJECT_ROOT)/examples
APPLICATIONS_DIR := $(PROJECT_ROOT)/applications

# Platform detection - only error if not running help target
ifeq (,$(filter help,$(MAKECMDGOALS)))
ifndef TARGET_PLATFORM
$(error TARGET_PLATFORM must be defined. Options: TI_C2000, STM32)
endif

# Include platform-specific configuration
ifeq ($(TARGET_PLATFORM),STM32)
include makefiles/stm32.mk
else ifeq ($(TARGET_PLATFORM),TI_C2000)
include makefiles/ti_c2000.mk
else
$(error Unsupported platform: $(TARGET_PLATFORM))
endif

# Build type configuration
BUILD_TYPE ?= Debug
ifeq ($(BUILD_TYPE),Debug)
CFLAGS += -DDEBUG -g
else ifeq ($(BUILD_TYPE),Release)
CFLAGS += -DNDEBUG -O2
else
$(error Invalid BUILD_TYPE: $(BUILD_TYPE). Use Debug or Release)
endif

# Common include directories
INCLUDES += -I$(CORE_DIR)
INCLUDES += -I$(PLATFORMS_DIR)

# Build directories (after platform configuration)
TARGET_MCU ?= default
BUILD_DIR := $(BUILD_BASE_DIR)/$(TARGET_PLATFORM)_$(TARGET_MCU)_$(BUILD_TYPE)
OBJ_DIR := $(BUILD_DIR)/obj
LIB_DIR := $(BUILD_DIR)/lib
BIN_DIR := $(BUILD_DIR)/bin
endif

# Platform-specific sources and includes
ifeq ($(TARGET_PLATFORM),STM32)
PLATFORM_SOURCES := $(PLATFORMS_DIR)/stm32/stm32_hal.c
INCLUDES += -I$(PLATFORMS_DIR)/stm32
EXECUTABLE_EXT := elf
else ifeq ($(TARGET_PLATFORM),TI_C2000)
PLATFORM_SOURCES := $(PLATFORMS_DIR)/ti_c2000/ti_c2000_hal.c
INCLUDES += -I$(PLATFORMS_DIR)/ti_c2000
EXECUTABLE_EXT := out
endif

# All sources for the middleware library
LIB_SOURCES := $(CORE_SOURCES) $(PLATFORM_SOURCES)
LIB_OBJECTS := $(patsubst %.c,$(OBJ_DIR)/%.o,$(notdir $(LIB_SOURCES)))

# Default target
.PHONY: all
all: directories middleware examples applications

# Create build directories
.PHONY: directories
directories:
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(LIB_DIR)
	@mkdir -p $(BIN_DIR)

# Build middleware library
.PHONY: middleware
middleware: directories $(LIB_DIR)/lib$(PROJECT_NAME).a

$(LIB_DIR)/lib$(PROJECT_NAME).a: $(LIB_OBJECTS)
	@echo "Creating library: $@"
	$(AR) rcs $@ $^
	@echo "Library created successfully"

# Core object files
$(OBJ_DIR)/hal.o: $(CORE_DIR)/hal.c
	@echo "Compiling: $<"
	$(CC) $(CFLAGS) $(INCLUDES) $(PLATFORM_DEFINES) -c $< -o $@

# Platform-specific object files
ifeq ($(TARGET_PLATFORM),STM32)
$(OBJ_DIR)/stm32_hal.o: $(PLATFORMS_DIR)/stm32/stm32_hal.c
	@echo "Compiling: $<"
	$(CC) $(CFLAGS) $(INCLUDES) $(PLATFORM_DEFINES) -c $< -o $@
else ifeq ($(TARGET_PLATFORM),TI_C2000)
$(OBJ_DIR)/ti_c2000_hal.o: $(PLATFORMS_DIR)/ti_c2000/ti_c2000_hal.c
	@echo "Compiling: $<"
	$(CC) $(CFLAGS) $(INCLUDES) $(PLATFORM_DEFINES) -c $< -o $@
endif

# Build examples
.PHONY: examples
examples: middleware
ifneq ($(BUILD_EXAMPLES),OFF)
	@echo "Building examples..."
	@$(MAKE) -f makefiles/examples.mk all
else
	@echo "Skipping examples (BUILD_EXAMPLES=OFF)"
endif

# Build applications
.PHONY: applications
applications: middleware
ifneq ($(BUILD_APPLICATIONS),OFF)
	@echo "Building applications..."
	@$(MAKE) -f makefiles/applications.mk all
else
	@echo "Skipping applications (BUILD_APPLICATIONS=OFF)"
endif

# Clean build artifacts
.PHONY: clean
clean:
	@echo "Cleaning build artifacts..."
	@rm -rf $(BUILD_DIR)
	@echo "Clean complete"

# Clean only applications
.PHONY: clean_applications
clean_applications:
	@echo "Cleaning applications..."
	@$(MAKE) -f makefiles/applications.mk clean_applications

# Clean only examples
.PHONY: clean_examples
clean_examples:
	@echo "Cleaning examples..."
	@$(MAKE) -f makefiles/examples.mk clean_examples

# Install targets
.PHONY: install
install: all
	@echo "Installing middleware framework..."
	@mkdir -p $(INSTALL_PREFIX)/lib
	@mkdir -p $(INSTALL_PREFIX)/include/mcu_middleware
	@mkdir -p $(INSTALL_PREFIX)/include/mcu_middleware/platform
	@cp $(LIB_DIR)/lib$(PROJECT_NAME).a $(INSTALL_PREFIX)/lib/
	@cp $(CORE_DIR)/*.h $(INSTALL_PREFIX)/include/mcu_middleware/
ifeq ($(TARGET_PLATFORM),STM32)
	@cp $(PLATFORMS_DIR)/stm32/*.h $(INSTALL_PREFIX)/include/mcu_middleware/platform/
else ifeq ($(TARGET_PLATFORM),TI_C2000)
	@cp $(PLATFORMS_DIR)/ti_c2000/*.h $(INSTALL_PREFIX)/include/mcu_middleware/platform/
endif
	@echo "Installation complete"

# Help target
.PHONY: help
help:
	@echo "MCU Middleware Framework Makefile"
	@echo "================================="
	@echo ""
	@echo "Usage:"
	@echo "  make TARGET_PLATFORM=<platform> [options]"
	@echo ""
	@echo "Required Variables:"
	@echo "  TARGET_PLATFORM    Target platform (STM32 or TI_C2000)"
	@echo ""
	@echo "Optional Variables:"
	@echo "  BUILD_TYPE         Build type (Debug or Release, default: Debug)"
	@echo "  BUILD_EXAMPLES     Build examples (ON or OFF, default: ON)"
	@echo "  BUILD_APPLICATIONS Build applications (ON or OFF, default: ON)"
	@echo "  TARGET_MCU         Target MCU (platform-specific)"
	@echo ""
	@echo "Targets:"
	@echo "  all               Build middleware library, examples, and applications"
	@echo "  middleware        Build middleware library only"
	@echo "  examples          Build examples only"
	@echo "  applications      Build applications only"
	@echo "  clean             Remove all build artifacts"
	@echo "  clean_examples    Clean examples only"
	@echo "  clean_applications Clean applications only"
	@echo "  install           Install library and headers"
	@echo "  help              Show this help message"
	@echo ""
	@echo "Examples:"
	@echo "  make TARGET_PLATFORM=STM32 TARGET_MCU=STM32G474xx"
	@echo "  make TARGET_PLATFORM=TI_C2000 TARGET_MCU=F28P55x BUILD_TYPE=Release"
	@echo "  make TARGET_PLATFORM=STM32 BUILD_EXAMPLES=OFF"
	@echo "  make TARGET_PLATFORM=STM32 applications"
	@echo "  make -f makefiles/applications.mk new_app APP_NAME=sensor_monitor"

# Debug target to show variables
.PHONY: debug
debug:
	@echo "Build Configuration:"
	@echo "==================="
	@echo "PROJECT_NAME: $(PROJECT_NAME)"
	@echo "VERSION: $(VERSION)"
ifdef TARGET_PLATFORM
	@echo "TARGET_PLATFORM: $(TARGET_PLATFORM)"
	@echo "BUILD_TYPE: $(BUILD_TYPE)"
	@echo "TARGET_MCU: $(TARGET_MCU)"
	@echo "CC: $(CC)"
	@echo "AR: $(AR)"
	@echo "CFLAGS: $(CFLAGS)"
	@echo "INCLUDES: $(INCLUDES)"
	@echo "PLATFORM_DEFINES: $(PLATFORM_DEFINES)"
	@echo "LIB_SOURCES: $(LIB_SOURCES)"
	@echo "LIB_OBJECTS: $(LIB_OBJECTS)"
else
	@echo "TARGET_PLATFORM: Not set (required for build)"
	@echo "Use: make TARGET_PLATFORM=<STM32|TI_C2000> debug"
endif
