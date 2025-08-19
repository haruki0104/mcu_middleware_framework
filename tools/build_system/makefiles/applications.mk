# Applications Makefile for MCU Middleware Framework
# Build real applications using the middleware library

# Applications directory (relative to project root)
APPLICATIONS_DIR := $(PROJECT_ROOT)/applications

# Available applications (auto-discovered)
AVAILABLE_APPS := $(shell if [ -d "$(APPLICATIONS_DIR)" ]; then find $(APPLICATIONS_DIR) -maxdepth 1 -type d -not -path $(APPLICATIONS_DIR) -exec basename {} \;; fi)

# Filter applications based on BUILD_APPS variable (if specified)
ifdef BUILD_APPS
APPS_TO_BUILD := $(filter $(BUILD_APPS), $(AVAILABLE_APPS))
else
APPS_TO_BUILD := $(AVAILABLE_APPS)
endif

# Application-specific build directory
APP_BUILD_DIR := $(BUILD_DIR)/applications

# Default target
.PHONY: all
all: directories $(APPS_TO_BUILD)

# Create application build directories
.PHONY: directories
directories:
	@mkdir -p $(APP_BUILD_DIR)

# Build each application
.PHONY: $(APPS_TO_BUILD)
$(APPS_TO_BUILD): %: $(APP_BUILD_DIR)/%.$(EXECUTABLE_EXT)

# Generic application build rule  
$(APP_BUILD_DIR)/%.$(EXECUTABLE_EXT): $(LIB_DIR)/lib$(PROJECT_NAME).a
	@echo "Building application: $*"
	@mkdir -p $(APP_BUILD_DIR)
	
	# Check if application directory exists
	@if [ ! -d "$(APPLICATIONS_DIR)/$*" ]; then \
		echo "Error: Application directory $(APPLICATIONS_DIR)/$* not found"; \
		exit 1; \
	fi
	
	# Find all source files for this application
	$(eval APP_SOURCES := $(shell find $(APPLICATIONS_DIR)/$* -name "*.c" -not -name "test_*.c" 2>/dev/null))
	$(eval APP_OBJECTS := $(patsubst %.c,$(APP_BUILD_DIR)/$*_%.o,$(notdir $(APP_SOURCES))))
	
	# Compile application source files
	@$(foreach src,$(APP_SOURCES), \
		echo "Compiling: $(src)"; \
		$(CC) $(CFLAGS) $(INCLUDES) -I$(APPLICATIONS_DIR)/$* $(PLATFORM_DEFINES) \
			-DAPP_NAME=\"$*\" -DAPP_VERSION=\"1.0.0\" \
			-c $(src) -o $(APP_BUILD_DIR)/$*_$(notdir $(src:.c=.o)); \
	)
	
	# Link the application
	@echo "Linking application: $*"
ifeq ($(TARGET_PLATFORM),STM32)
	$(call create_stm32_executable,$@,$(APP_OBJECTS))
else ifeq ($(TARGET_PLATFORM),TI_C2000)
	$(call create_c2000_executable,$@,$(APP_OBJECTS))
else
	$(CC) $(LDFLAGS) $(APP_OBJECTS) -L$(LIB_DIR) -l$(PROJECT_NAME) -o $@
endif
	
	@echo "Application $* built successfully"

# Individual application targets with dependencies
.PHONY: motor_controller
motor_controller: $(APP_BUILD_DIR)/motor_controller.$(EXECUTABLE_EXT)

.PHONY: sensor_monitor
sensor_monitor: $(APP_BUILD_DIR)/sensor_monitor.$(EXECUTABLE_EXT)

.PHONY: data_logger
data_logger: $(APP_BUILD_DIR)/data_logger.$(EXECUTABLE_EXT)

.PHONY: communication_gateway
communication_gateway: $(APP_BUILD_DIR)/communication_gateway.$(EXECUTABLE_EXT)

.PHONY: industrial_hmi
industrial_hmi: $(APP_BUILD_DIR)/industrial_hmi.$(EXECUTABLE_EXT)

# Build specific application with custom configuration
define build_application_with_config
.PHONY: $(1)_$(2)
$(1)_$(2): $(APP_BUILD_DIR)/$(1)_$(2).$(EXECUTABLE_EXT)

$(APP_BUILD_DIR)/$(1)_$(2).$(EXECUTABLE_EXT): $(APPLICATIONS_DIR)/$(1)/main.c $(LIB_DIR)/lib$(PROJECT_NAME).a
	@echo "Building application $(1) with configuration $(2)"
	@mkdir -p $(APP_BUILD_DIR)
	
	$$(eval APP_SOURCES := $$(shell find $(APPLICATIONS_DIR)/$(1) -name "*.c" -not -name "test_*.c"))
	$$(eval APP_OBJECTS := $$(patsubst %.c,$(APP_BUILD_DIR)/$(1)_$(2)_%.o,$$(notdir $$(APP_SOURCES))))
	$$(eval CONFIG_DEFINES := -DAPP_CONFIG_$(shell echo $(2) | tr a-z A-Z)=1)
	
	@$$(foreach src,$$(APP_SOURCES), \
		echo "Compiling: $$(src) [$(2)]"; \
		$(CC) $(CFLAGS) $(INCLUDES) -I$(APPLICATIONS_DIR)/$(1) -I$(APPLICATIONS_DIR)/$(1)/configs/$(2) \
			$(PLATFORM_DEFINES) $$(CONFIG_DEFINES) \
			-DAPP_NAME=\"$(1)\" -DAPP_VERSION=\"1.0.0\" -DAPP_CONFIG=\"$(2)\" \
			-c $$(src) -o $(APP_BUILD_DIR)/$(1)_$(2)_$$(notdir $$(src:.c=.o)); \
	)
	
	@echo "Linking application $(1) [$(2)]"
ifeq ($(TARGET_PLATFORM),STM32)
	$$(call create_stm32_executable,$$@,$$(APP_OBJECTS))
else ifeq ($(TARGET_PLATFORM),TI_C2000)
	$$(call create_c2000_executable,$$@,$$(APP_OBJECTS))
else
	$(CC) $(LDFLAGS) $$(APP_OBJECTS) -L$(LIB_DIR) -l$(PROJECT_NAME) -o $$@
endif
	
	@echo "Application $(1) [$(2)] built successfully"
endef

# Generate build rules for applications with multiple configurations
$(eval $(call build_application_with_config,motor_controller,basic))
$(eval $(call build_application_with_config,motor_controller,advanced))
$(eval $(call build_application_with_config,sensor_monitor,simple))
$(eval $(call build_application_with_config,sensor_monitor,industrial))

# Clean applications
.PHONY: clean_applications
clean_applications:
	@echo "Cleaning applications..."
	@rm -rf $(APP_BUILD_DIR)
	@echo "Applications cleaned"

# Clean specific application
.PHONY: clean_%
clean_%:
	@echo "Cleaning application: $*"
	@rm -f $(APP_BUILD_DIR)/$**
	@echo "Application $* cleaned"

# List available applications
.PHONY: list_applications
list_applications:
	@echo "Available applications:"
	@for app in $(AVAILABLE_APPS); do \
		echo "  $$app"; \
		if [ -f "$(APPLICATIONS_DIR)/$$app/README.md" ]; then \
			head -n 1 "$(APPLICATIONS_DIR)/$$app/README.md" | sed 's/^#* */    Description: /'; \
		fi; \
		echo ""; \
	done

# Application information
.PHONY: app_info_%
app_info_%:
	@echo "Application Information: $*"
	@echo "========================"
	@if [ -d "$(APPLICATIONS_DIR)/$*" ]; then \
		echo "Path: $(APPLICATIONS_DIR)/$*"; \
		echo "Sources:"; \
		find "$(APPLICATIONS_DIR)/$*" -name "*.c" -exec echo "  {}" \;; \
		echo "Headers:"; \
		find "$(APPLICATIONS_DIR)/$*" -name "*.h" -exec echo "  {}" \;; \
		if [ -f "$(APPLICATIONS_DIR)/$*/README.md" ]; then \
			echo ""; \
			echo "Description:"; \
			head -n 10 "$(APPLICATIONS_DIR)/$*/README.md"; \
		fi; \
	else \
		echo "Application $* not found"; \
	fi

# Test applications (if test files exist)
.PHONY: test_applications
test_applications:
	@echo "Running application tests..."
	@for app in $(APPS_TO_BUILD); do \
		if [ -f "$(APPLICATIONS_DIR)/$$app/test_main.c" ]; then \
			echo "Testing application: $$app"; \
			$(CC) $(CFLAGS) $(INCLUDES) -I$(APPLICATIONS_DIR)/$$app $(PLATFORM_DEFINES) \
				-DUNIT_TEST=1 \
				$(APPLICATIONS_DIR)/$$app/test_main.c \
				$(APPLICATIONS_DIR)/$$app/main.c \
				-L$(LIB_DIR) -l$(PROJECT_NAME) \
				-o $(APP_BUILD_DIR)/test_$$app; \
			if [ -x "$(APP_BUILD_DIR)/test_$$app" ]; then \
				echo "Running test for $$app..."; \
				$(APP_BUILD_DIR)/test_$$app || echo "Test failed for $$app"; \
			fi; \
		fi; \
	done

# Package applications for distribution
.PHONY: package_applications
package_applications: all
	@echo "Packaging applications..."
	@mkdir -p $(BUILD_DIR)/packages
	@for app in $(APPS_TO_BUILD); do \
		if [ -f "$(APP_BUILD_DIR)/$$app.$(EXECUTABLE_EXT)" ]; then \
			echo "Packaging $$app..."; \
			mkdir -p "$(BUILD_DIR)/packages/$$app"; \
			cp "$(APP_BUILD_DIR)/$$app.$(EXECUTABLE_EXT)" "$(BUILD_DIR)/packages/$$app/"; \
			if [ -f "$(APP_BUILD_DIR)/$$app.$(EXECUTABLE_EXT).hex" ]; then \
				cp "$(APP_BUILD_DIR)/$$app.$(EXECUTABLE_EXT).hex" "$(BUILD_DIR)/packages/$$app/"; \
			fi; \
			if [ -f "$(APP_BUILD_DIR)/$$app.$(EXECUTABLE_EXT).bin" ]; then \
				cp "$(APP_BUILD_DIR)/$$app.$(EXECUTABLE_EXT).bin" "$(BUILD_DIR)/packages/$$app/"; \
			fi; \
			cp -r "$(APPLICATIONS_DIR)/$$app"/*.md "$(BUILD_DIR)/packages/$$app/" 2>/dev/null || true; \
			tar -czf "$(BUILD_DIR)/packages/$$app-$(TARGET_PLATFORM)-$(TARGET_MCU).tar.gz" \
				-C "$(BUILD_DIR)/packages" "$$app"; \
			echo "Package created: $$app-$(TARGET_PLATFORM)-$(TARGET_MCU).tar.gz"; \
		fi; \
	done

# Flash specific application
.PHONY: flash_%
flash_%: $(APP_BUILD_DIR)/%.$(EXECUTABLE_EXT)
	@echo "Flashing application: $*"
	@python3 $(PROJECT_ROOT)/tools/flash/flash_tool.py \
		--platform $(TARGET_PLATFORM) \
		--mcu $(TARGET_MCU) \
		--firmware $<

# Debug specific application
.PHONY: debug_%
debug_%: $(APP_BUILD_DIR)/%.$(EXECUTABLE_EXT)
	@echo "Starting debug session for application: $*"
ifeq ($(TARGET_PLATFORM),STM32)
	@openocd -f interface/stlink.cfg -f target/stm32g4x.cfg &
	@sleep 2
	@arm-none-eabi-gdb $< \
		-ex "target extended-remote localhost:3333" \
		-ex "load" \
		-ex "monitor reset halt"
else ifeq ($(TARGET_PLATFORM),TI_C2000)
	@echo "Please use Code Composer Studio for TI C2000 debugging"
	@echo "Load file: $<"
endif

# Help target
.PHONY: help
help:
	@echo "MCU Middleware Framework - Applications Makefile"
	@echo "==============================================="
	@echo ""
	@echo "Available targets:"
	@echo "  all                    - Build all applications"
	@echo "  <app_name>            - Build specific application"
	@echo "  <app_name>_<config>   - Build application with specific configuration"
	@echo "  clean_applications    - Clean all applications"
	@echo "  clean_<app_name>      - Clean specific application"
	@echo "  list_applications     - List available applications"
	@echo "  app_info_<app_name>   - Show application information"
	@echo "  test_applications     - Run application tests"
	@echo "  package_applications  - Package applications for distribution"
	@echo "  flash_<app_name>      - Flash application to target"
	@echo "  debug_<app_name>      - Start debug session"
	@echo ""
	@echo "Variables:"
	@echo "  BUILD_APPS            - Specific applications to build (space-separated)"
	@echo "  BUILD_APPLICATIONS    - Enable/disable application builds (ON/OFF)"
	@echo ""
	@echo "Examples:"
	@echo "  make -f applications.mk motor_controller"
	@echo "  make -f applications.mk motor_controller_advanced"
	@echo "  make -f applications.mk BUILD_APPS=\"motor_controller sensor_monitor\""
	@echo "  make -f applications.mk flash_motor_controller"
	@echo "  make -f applications.mk debug_sensor_monitor"