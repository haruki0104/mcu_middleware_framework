# TI C2000 Platform-specific Makefile Configuration
# TI C2000 toolchain and DriverLib configuration
# Supports TI-RTOS integration for real-time applications

# Default toolchain paths
TI_C2000_TOOLCHAIN_PATH ?= /opt/ti/ccs/tools/compiler/ti-cgt-c2000
C2000WARE_PATH ?= /opt/ti/c2000/C2000Ware
XDC_INSTALL_DIR ?= /opt/ti/xdctools_3_62_00_08_core
TIRTOS_INSTALL_DIR ?= $(C2000WARE_PATH)

# Default MCU if not specified
TARGET_MCU ?= F28P55x

# Toolchain configuration
CC := $(TI_C2000_TOOLCHAIN_PATH)/bin/cl2000
CXX := $(TI_C2000_TOOLCHAIN_PATH)/bin/cl2000
AS := $(TI_C2000_TOOLCHAIN_PATH)/bin/cl2000
AR := $(TI_C2000_TOOLCHAIN_PATH)/bin/ar2000
OBJCOPY := $(TI_C2000_TOOLCHAIN_PATH)/bin/ofd2000

# MCU-specific configuration
ifeq ($(TARGET_MCU),F28P55x)
MCU_DEFINE := __TMS320C28XX_FPU64__
MCU_INCLUDE_DIR := $(C2000WARE_PATH)/device_support/f28p55x
MCU_DRIVERLIB_DIR := $(C2000WARE_PATH)/driverlib/f28p55x/driverlib
MCU_LINKER_CMD := $(MCU_INCLUDE_DIR)/common/cmd/28p55x_generic_ram.cmd
else ifeq ($(TARGET_MCU),F28P65x)
MCU_DEFINE := __TMS320C28XX_FPU64__
MCU_INCLUDE_DIR := $(C2000WARE_PATH)/device_support/f28p65x
MCU_DRIVERLIB_DIR := $(C2000WARE_PATH)/driverlib/f28p65x/driverlib
MCU_LINKER_CMD := $(MCU_INCLUDE_DIR)/common/cmd/28p65x_generic_ram.cmd
else
$(error Unsupported TI C2000 MCU: $(TARGET_MCU))
endif

# TI C2000 includes
TI_C2000_INCLUDES := -I$(MCU_INCLUDE_DIR)/headers/include
TI_C2000_INCLUDES += -I$(MCU_INCLUDE_DIR)/common/include
TI_C2000_INCLUDES += -I$(MCU_DRIVERLIB_DIR)
TI_C2000_INCLUDES += -I$(TI_C2000_TOOLCHAIN_PATH)/include

# TI-RTOS includes (if enabled)
ifdef USE_TI_RTOS
TI_C2000_INCLUDES += -I$(TIRTOS_INSTALL_DIR)/source
TI_C2000_INCLUDES += -I$(XDC_INSTALL_DIR)/packages
TI_C2000_INCLUDES += -I$(XDC_INSTALL_DIR)/packages/ti/sysbios
endif

# Add TI C2000 includes to global includes
INCLUDES += $(TI_C2000_INCLUDES)

# Compiler flags
CFLAGS := -v28                    # C28x architecture
CFLAGS += -ml                     # Large memory model
CFLAGS += -mt                     # Unified memory model
CFLAGS += --float_support=fpu64   # 64-bit FPU support
CFLAGS += --tmu_support=tmu1      # TMU support
CFLAGS += --vcu_support=vcu0      # VCU support
CFLAGS += --fp_mode=relaxed       # Floating point mode
CFLAGS += --include_path=$(TI_C2000_TOOLCHAIN_PATH)/include

# Debug/Release specific flags
ifeq ($(BUILD_TYPE),Debug)
CFLAGS += -g --symdebug:dwarf
else
CFLAGS += -O2 --opt_for_speed=5
endif

# Platform-specific defines
PLATFORM_DEFINES := -D$(MCU_DEFINE)
PLATFORM_DEFINES += -D__TMS320C28XX__
PLATFORM_DEFINES += -DCURRENT_PLATFORM=PLATFORM_TI_C2000
PLATFORM_DEFINES += -D$(TARGET_MCU)=1

# TI-RTOS defines (if enabled)
ifdef USE_TI_RTOS
PLATFORM_DEFINES += -DUSE_TI_RTOS=1
PLATFORM_DEFINES += -Dxdc_target_types__=ti/targets/std.h
PLATFORM_DEFINES += -Dxdc_target_name__=C28_float
endif

# Linker flags
LDFLAGS := -v28
LDFLAGS += -ml
LDFLAGS += -mt
LDFLAGS += --stack_size=0x200
LDFLAGS += --heap_size=0x200
LDFLAGS += -m$(BIN_DIR)/$(PROJECT_NAME).map
LDFLAGS += --reread_libs
LDFLAGS += --warn_sections
LDFLAGS += --display_error_number
LDFLAGS += --rom_model
LDFLAGS += --priority
LDFLAGS += -i$(TI_C2000_TOOLCHAIN_PATH)/lib
LDFLAGS += -i$(TI_C2000_TOOLCHAIN_PATH)/include
LDFLAGS += --library=libc.a

# TI-RTOS libraries (if enabled)
ifdef USE_TI_RTOS
LDFLAGS += --library=$(TIRTOS_INSTALL_DIR)/lib/ti.sysbios.ae28fp
LDFLAGS += --library=$(TIRTOS_INSTALL_DIR)/lib/ti.drivers.ae28fp
endif

LDFLAGS += $(MCU_LINKER_CMD)

# DriverLib library path
DRIVERLIB_PATH := $(MCU_DRIVERLIB_DIR)/ccs/Debug/driverlib.lib

# Check if DriverLib exists
ifeq (,$(wildcard $(DRIVERLIB_PATH)))
$(warning DriverLib not found at $(DRIVERLIB_PATH))
$(warning Please build DriverLib first or check C2000WARE_PATH)
DRIVERLIB_PATH := 
endif

# Function to create TI C2000 executable
define create_c2000_executable
$(1): $(2) $(LIB_DIR)/lib$(PROJECT_NAME).a
	@echo "Linking TI C2000 executable: $$@"
	$(CC) $(LDFLAGS) $$^ -L$(LIB_DIR) -l$(PROJECT_NAME) $(if $(DRIVERLIB_PATH),$(DRIVERLIB_PATH)) -o $$@.out
	
	@echo "Size information:"
	@if [ -f "$$@.out" ]; then \
		echo "Executable created: $$@.out"; \
		ls -la $$@.out; \
	fi
endef

# DriverLib handling
ifneq ($(DRIVERLIB_PATH),)
.PHONY: check_driverlib
check_driverlib:
	@echo "DriverLib found at: $(DRIVERLIB_PATH)"
	@echo "DriverLib size: $$(ls -lh $(DRIVERLIB_PATH) | awk '{print $$5}')"

else
.PHONY: check_driverlib
check_driverlib:
	@echo "WARNING: DriverLib not found!"
	@echo "Expected location: $(DRIVERLIB_PATH)"
	@echo "Please ensure C2000Ware is installed and DriverLib is built"
	@echo "To build DriverLib:"
	@echo "  1. Navigate to $(MCU_DRIVERLIB_DIR)"
	@echo "  2. Build using Code Composer Studio or make"

.PHONY: build_driverlib
build_driverlib:
	@echo "Attempting to build DriverLib..."
	@if [ -d "$(MCU_DRIVERLIB_DIR)" ]; then \
		echo "Building DriverLib in $(MCU_DRIVERLIB_DIR)"; \
		cd $(MCU_DRIVERLIB_DIR) && \
		if [ -f "Makefile" ]; then \
			make; \
		elif [ -f "driverlib.projectspec" ]; then \
			echo "Please build DriverLib using Code Composer Studio"; \
		else \
			echo "No build system found for DriverLib"; \
		fi; \
	else \
		echo "DriverLib directory not found: $(MCU_DRIVERLIB_DIR)"; \
	fi
endif

# Additional targets for TI C2000
.PHONY: c2000_info
c2000_info:
	@echo "TI C2000 Configuration:"
	@echo "======================"
	@echo "TARGET_MCU: $(TARGET_MCU)"
	@echo "MCU_DEFINE: $(MCU_DEFINE)"
	@echo "TI_C2000_TOOLCHAIN_PATH: $(TI_C2000_TOOLCHAIN_PATH)"
	@echo "C2000WARE_PATH: $(C2000WARE_PATH)"
	@echo "MCU_INCLUDE_DIR: $(MCU_INCLUDE_DIR)"
	@echo "MCU_DRIVERLIB_DIR: $(MCU_DRIVERLIB_DIR)"
	@echo "MCU_LINKER_CMD: $(MCU_LINKER_CMD)"
	@echo "DRIVERLIB_PATH: $(DRIVERLIB_PATH)"
	@echo ""
	@$(MAKE) check_driverlib

# Verify toolchain
.PHONY: verify_toolchain
verify_toolchain:
	@echo "Verifying TI C2000 toolchain..."
	@if [ -f "$(CC)" ]; then \
		echo "✓ Compiler found: $(CC)"; \
		$(CC) --version 2>/dev/null | head -1 || echo "Version info not available"; \
	else \
		echo "✗ Compiler not found: $(CC)"; \
		echo "Please check TI_C2000_TOOLCHAIN_PATH"; \
	fi
	@if [ -f "$(AR)" ]; then \
		echo "✓ Archiver found: $(AR)"; \
	else \
		echo "✗ Archiver not found: $(AR)"; \
	fi
	@if [ -d "$(C2000WARE_PATH)" ]; then \
		echo "✓ C2000Ware found: $(C2000WARE_PATH)"; \
	else \
		echo "✗ C2000Ware not found: $(C2000WARE_PATH)"; \
		echo "Please check C2000WARE_PATH"; \
	fi

# Clean TI C2000 specific files
.PHONY: clean_c2000
clean_c2000:
	@echo "Cleaning TI C2000 specific files..."
	@rm -f $(BIN_DIR)/*.out
	@rm -f $(BIN_DIR)/*.map
