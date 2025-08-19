# TI-RTOS Integration Guide

This guide explains how to integrate TI-RTOS (Real-Time Operating System) with the MCU Middleware Framework, specifically for TI C2000 applications.

## Table of Contents

1. [Overview](#overview)
2. [Prerequisites](#prerequisites)
3. [Setting Up TI-RTOS](#setting-up-ti-rtos)
4. [Configuration](#configuration)
5. [Application Development](#application-development)
6. [Build System Integration](#build-system-integration)
7. [Performance Optimization](#performance-optimization)
8. [Debugging and Troubleshooting](#debugging-and-troubleshooting)

## Overview

TI-RTOS provides a real-time, multitasking kernel optimized for TI microcontrollers. Integration with the MCU Middleware Framework enables:

- **Deterministic Real-time Performance**: Preemptive multitasking with priority-based scheduling
- **Resource Management**: Semaphores, mutexes, mailboxes, and memory management
- **Power Management**: Idle task power optimization
- **Debugging Support**: System analyzer and real-time debugging
- **Scalability**: Easy addition of new tasks and features

### Benefits for PSU Controller

- **Precise Timing**: 10kHz control loop with deterministic execution
- **Task Separation**: Control, telemetry, and communication in separate tasks
- **Interrupt Management**: Efficient interrupt handling and task synchronization
- **Memory Protection**: Heap and stack management with overflow detection

## Prerequisites

### Software Requirements

1. **TI Code Composer Studio (CCS)** v12.0 or later
2. **C2000Ware SDK** v5.0 or later
3. **TI-RTOS for C2000** (included in C2000Ware)
4. **XDCtools** v3.62 or later

### Hardware Requirements

- TI C2000 microcontroller (F28P55x, F28P65x, etc.)
- Minimum 8KB RAM for RTOS overhead
- Hardware timer for system tick

### Verification

Verify installation:

```bash
# Check CCS installation
ls /opt/ti/ccs*/eclipse/

# Check C2000Ware installation
ls /opt/ti/c2000/C2000Ware*/

# Check XDCtools
ls /opt/ti/xdctools*/
```

## Setting Up TI-RTOS

### Step 1: Environment Configuration

Set environment variables in your build system:

```bash
# In build_config.json
{
  "platforms": {
    "TI_C2000": {
      "toolchain_path": "/opt/ti/ccs/tools/compiler/ti-cgt-c2000",
      "c2000ware_path": "/opt/ti/c2000/C2000Ware",
      "xdctools_path": "/opt/ti/xdctools_3_62_00_08_core",
      "tirtos_path": "/opt/ti/c2000/C2000Ware/driverlib",
      "default_mcu": "F28P55x"
    }
  }
}
```

### Step 2: Project Structure

Create TI-RTOS specific files in your application:

```
applications/psu_controller/
├── main.c                  # Application main file
├── app_config.h           # Application configuration
├── psu_controller.cfg     # TI-RTOS configuration file
├── makefile_rtos.mk       # RTOS-specific makefile
└── README.md              # Documentation
```

### Step 3: Configuration File Creation

The `.cfg` file configures TI-RTOS modules and parameters:

```javascript
// psu_controller.cfg
var BIOS = xdc.useModule('ti.sysbios.BIOS');
var Task = xdc.useModule('ti.sysbios.knl.Task');
var Semaphore = xdc.useModule('ti.sysbios.knl.Semaphore');
var Mailbox = xdc.useModule('ti.sysbios.knl.Mailbox');
var Clock = xdc.useModule('ti.sysbios.knl.Clock');

// System configuration
BIOS.clockEnabled = true;
BIOS.taskEnabled = true;
Clock.tickPeriod = 1000;  // 1ms tick

// Memory configuration
BIOS.heapSize = 0x2000;   // 8KB heap

// Task configuration
Task.defaultStackSize = 512;
Task.idleTaskStackSize = 256;
```

## Configuration

### Basic RTOS Configuration

#### System Configuration

```javascript
// Basic system setup
var BIOS = xdc.useModule('ti.sysbios.BIOS');
BIOS.clockEnabled = true;
BIOS.taskEnabled = true;
BIOS.swiEnabled = true;

// Configure system tick (1ms for precise timing)
var Clock = xdc.useModule('ti.sysbios.knl.Clock');
Clock.tickPeriod = 1000;  // microseconds
```

#### Memory Management

```javascript
// Configure heap and memory
var HeapMem = xdc.useModule('ti.sysbios.heaps.HeapMem');
var Memory = xdc.useModule('xdc.runtime.Memory');

var heapMemParams = new HeapMem.Params();
heapMemParams.size = 0x2000;  // 8KB heap
heapMemParams.sectionName = "systemHeap";
var heap0 = HeapMem.create(heapMemParams);
Memory.defaultHeapInstance = heap0;
```

#### Task Configuration

```javascript
// Configure tasks
var Task = xdc.useModule('ti.sysbios.knl.Task');
Task.defaultStackSize = 512;
Task.idleTaskStackSize = 256;

// Enable task hooks for debugging
Task.enableIdleTask = true;
```

### Advanced Configuration

#### Interrupt Configuration

```javascript
// Configure hardware interrupts
var Hwi = xdc.useModule('ti.sysbios.hal.Hwi');
Hwi.dispatcherSwiSupport = true;
Hwi.dispatcherTaskSupport = true;
Hwi.dispatcherAutoNestingSupport = true;

// ADC interrupt (high priority)
var adcHwi = Hwi.create(32, "&adcISR");
adcHwi.priority = 1;
adcHwi.enableInt = true;

// PWM interrupt (high priority)
var pwmHwi = Hwi.create(33, "&pwmISR");
pwmHwi.priority = 2;
pwmHwi.enableInt = true;
```

#### Synchronization Objects

```javascript
// Semaphores for synchronization
var Semaphore = xdc.useModule('ti.sysbios.knl.Semaphore');

// Mailboxes for inter-task communication
var Mailbox = xdc.useModule('ti.sysbios.knl.Mailbox');
```

#### Memory Sections

```javascript
// Configure memory sections for optimal performance
Program.sectMap[".text"] = "FLASH";
Program.sectMap[".const"] = "FLASH";
Program.sectMap[".cinit"] = "FLASH";

Program.sectMap[".stack"] = "SARAM";
Program.sectMap[".bss"] = "SARAM";
Program.sectMap[".data"] = "SARAM";
Program.sectMap[".sysmem"] = "SARAM";
Program.sectMap["systemHeap"] = "SARAM";

// Fast access sections for critical code
Program.sectMap[".TI.ramfunc"] = "SARAM";
Program.sectMap[".fastdata"] = "SARAM";
```

## Application Development

### Task Structure Design

#### Task Hierarchy

```c
// Task priorities (higher number = higher priority)
#define CONTROL_TASK_PRIORITY   3   // Highest - real-time control
#define TELEMETRY_TASK_PRIORITY 2   // Medium - monitoring
#define COMM_TASK_PRIORITY      1   // Lowest - communication
```

#### Task Implementation

```c
#ifdef USE_TI_RTOS
#include <ti/sysbios/BIOS.h>
#include <ti/sysbios/knl/Task.h>
#include <ti/sysbios/knl/Semaphore.h>
#include <ti/sysbios/knl/Mailbox.h>

// Task handles and parameters
static Task_Handle controlTaskHandle;
static Task_Params controlTaskParams;
static Char controlTaskStack[1024];

// Control task function
static Void controlTask(UArg arg0, UArg arg1)
{
    while (1) {
        // Wait for ADC completion
        Semaphore_pend(adcSemaphore, BIOS_WAIT_FOREVER);
        
        // Execute control loop
        control_loop();
        
        // Sleep until next control period
        Task_sleep(1);  // 1ms sleep
    }
}

// Task creation
static void create_rtos_tasks(void)
{
    // Initialize control task
    Task_Params_init(&controlTaskParams);
    controlTaskParams.stackSize = sizeof(controlTaskStack);
    controlTaskParams.stack = &controlTaskStack;
    controlTaskParams.priority = CONTROL_TASK_PRIORITY;
    controlTaskHandle = Task_create(controlTask, &controlTaskParams, NULL);
}
#endif
```

### Synchronization Mechanisms

#### Semaphores for Interrupt Synchronization

```c
// ADC completion semaphore
static Semaphore_Handle adcSemaphore;

// ADC interrupt service routine
void adcISR(void)
{
    // Clear interrupt flag
    ADC_clearIntFlag(ADCA_BASE, ADC_INT_NUMBER1);
    
    // Signal completion to control task
    Semaphore_post(adcSemaphore);
}

// Initialize semaphore
static void init_synchronization(void)
{
    Semaphore_Params semParams;
    Semaphore_Params_init(&semParams);
    adcSemaphore = Semaphore_create(0, &semParams, NULL);
}
```

#### Mailboxes for Inter-Task Communication

```c
// Command mailbox for communication between tasks
static Mailbox_Handle commandMailbox;

typedef struct {
    uint8_t command;
    uint8_t rail_id;
    float value;
} psu_command_t;

// Send command from communication task
static void send_command(uint8_t cmd, uint8_t rail, float value)
{
    psu_command_t command = {cmd, rail, value};
    Mailbox_post(commandMailbox, &command, BIOS_NO_WAIT);
}

// Receive command in control task
static void process_commands_rtos(void)
{
    psu_command_t command;
    if (Mailbox_pend(commandMailbox, &command, BIOS_NO_WAIT)) {
        // Process command
        switch (command.command) {
            case CMD_SET_VOLTAGE:
                voltage_rails[command.rail_id].voltage_setpoint = command.value;
                break;
            // ... other commands
        }
    }
}
```

### Memory Management

#### Dynamic Memory Allocation

```c
#include <xdc/runtime/Memory.h>
#include <xdc/runtime/Error.h>

// Allocate memory for buffers
static void* allocate_buffer(size_t size)
{
    Error_Block eb;
    Error_init(&eb);
    
    void* buffer = Memory_alloc(NULL, size, 0, &eb);
    if (buffer == NULL) {
        // Handle allocation failure
        System_printf("Memory allocation failed\n");
    }
    
    return buffer;
}

// Free allocated memory
static void free_buffer(void* buffer, size_t size)
{
    Memory_free(NULL, buffer, size);
}
```

#### Stack Monitoring

```c
// Check task stack usage
static void check_stack_usage(void)
{
    size_t stackSize = Task_getStackSize(controlTaskHandle);
    char* stackBase = (char*)Task_getStackBase(controlTaskHandle);
    
    // Calculate used stack (simplified)
    size_t usedStack = stackSize - Task_getUnusedStackSize(controlTaskHandle);
    
    if (usedStack > (stackSize * 0.8)) {  // 80% threshold
        System_printf("Warning: High stack usage on control task\n");
    }
}
```

## Build System Integration

### Makefile Integration

Update the TI C2000 makefile to support RTOS builds:

```makefile
# In makefiles/ti_c2000.mk

# TI-RTOS support
ifdef USE_TI_RTOS
    # XDC tools configuration
    XDC_INSTALL_DIR ?= /opt/ti/xdctools_3_62_00_08_core
    TIRTOS_INSTALL_DIR ?= $(C2000WARE_PATH)
    
    # XDC configuration
    XDC_CFG = $(APP_NAME).cfg
    XDC_PLATFORM = ti.platforms.tms320x28:$(TARGET_MCU)
    
    # Additional includes for RTOS
    INCLUDES += -I$(TIRTOS_INSTALL_DIR)/source
    INCLUDES += -I$(XDC_INSTALL_DIR)/packages
    
    # RTOS libraries
    LDFLAGS += -l$(TIRTOS_INSTALL_DIR)/lib/ti.sysbios.a$(SUFFIX)
    LDFLAGS += -l$(TIRTOS_INSTALL_DIR)/lib/ti.drivers.a$(SUFFIX)
    
    # XDC generated files
    GENERATED_SOURCES = $(BUILD_DIR)/configPkg/linker.cmd
    GENERATED_SOURCES += $(BUILD_DIR)/configPkg/compiler.opt
    
    # XDC build rule
    $(BUILD_DIR)/configPkg/linker.cmd: $(XDC_CFG)
        $(XDC_INSTALL_DIR)/xs --xdcpath="$(TIRTOS_INSTALL_DIR)" \
            xdc.tools.configuro -o $(BUILD_DIR)/configPkg \
            -t ti.targets.C28_float -p $(XDC_PLATFORM) \
            -r release -c "$(TI_C2000_TOOLCHAIN_PATH)" $<
endif
```

### Python Build Script Updates

```python
# In tools/build_system/build.py

def build_with_rtos(self, platform, mcu, build_type):
    """Build application with TI-RTOS support"""
    
    # Set RTOS environment variables
    rtos_env = {
        'USE_TI_RTOS': '1',
        'XDC_INSTALL_DIR': '/opt/ti/xdctools_3_62_00_08_core',
        'TIRTOS_INSTALL_DIR': self.config['platforms'][platform]['c2000ware_path']
    }
    
    # Update make command
    make_cmd = [
        "make",
        f"TARGET_PLATFORM={platform}",
        f"TARGET_MCU={mcu}",
        f"BUILD_TYPE={build_type}",
        "USE_TI_RTOS=1"
    ]
    
    # Execute build
    subprocess.run(make_cmd, env={**os.environ, **rtos_env}, check=True)
```

### Docker Integration

Update Dockerfile for TI-RTOS support:

```dockerfile
# TI-RTOS build stage
FROM ti-c2000-toolchain AS ti-c2000-rtos-build

# Install XDCtools
RUN wget -q http://software-dl.ti.com/dsps/dsps_public_sw/sdo_sb/targetcontent/rtsc/xdctools_3_62_00_08_core_linux.tar.gz && \
    tar -xzf xdctools_3_62_00_08_core_linux.tar.gz -C /opt/ti/ && \
    rm xdctools_3_62_00_08_core_linux.tar.gz

# Set environment variables
ENV XDC_INSTALL_DIR=/opt/ti/xdctools_3_62_00_08_core
ENV TIRTOS_INSTALL_DIR=/opt/ti/c2000/C2000Ware

# Build with RTOS support
RUN cd /workspace && \
    python3 tools/build_system/build.py --platform TI_C2000 --applications --rtos
```

## Performance Optimization

### Task Optimization

#### Priority Assignment

```c
// Optimal priority assignment for PSU controller
#define EMERGENCY_TASK_PRIORITY     15  // Emergency shutdown
#define ADC_ISR_PRIORITY           14  // ADC interrupt
#define CONTROL_TASK_PRIORITY      10  // Control loop
#define PWM_UPDATE_TASK_PRIORITY   9   // PWM updates
#define TELEMETRY_TASK_PRIORITY    5   // Telemetry collection
#define COMM_TASK_PRIORITY         2   // Communication
#define IDLE_TASK_PRIORITY         0   // System idle
```

#### Task Timing Analysis

```c
// Timing measurement for control task
static void measure_task_timing(void)
{
    uint32_t start_time = Clock_getTicks();
    
    // Execute control loop
    control_loop();
    
    uint32_t end_time = Clock_getTicks();
    uint32_t execution_time = end_time - start_time;
    
    // Check if execution time exceeds deadline
    if (execution_time > MAX_CONTROL_LOOP_TIME_TICKS) {
        System_printf("Control loop deadline missed: %d ticks\n", execution_time);
    }
}
```

### Memory Optimization

#### Stack Size Optimization

```c
// Optimal stack sizes based on profiling
#define CONTROL_TASK_STACK_SIZE     1024    // High due to PID calculations
#define TELEMETRY_TASK_STACK_SIZE   512     // Medium for data processing
#define COMM_TASK_STACK_SIZE        512     // Medium for string processing
#define IDLE_TASK_STACK_SIZE        256     // Minimal for idle operations
```

#### Heap Management

```c
// Configure heap for optimal performance
var heapMemParams = new HeapMem.Params();
heapMemParams.size = 0x2000;  // 8KB heap
heapMemParams.align = 8;      // 8-byte alignment for performance
heapMemParams.sectionName = "systemHeap";
```

### Interrupt Optimization

#### Interrupt Latency Reduction

```c
// Configure for minimal interrupt latency
var Hwi = xdc.useModule('ti.sysbios.hal.Hwi');
Hwi.dispatcherAutoNestingSupport = true;  // Enable interrupt nesting
Hwi.dispatcherSwiSupport = false;         // Disable if not needed
Hwi.dispatcherTaskSupport = true;         // Enable task scheduling from ISR
```

#### Fast Interrupt Response

```c
// Use fast interrupt for critical control loops
#pragma CODE_SECTION(fastControlISR, ".TI.ramfunc")
interrupt void fastControlISR(void)
{
    // Minimal processing in ISR
    // Signal semaphore for task processing
    Semaphore_post(controlSemaphore);
    
    // Clear interrupt flag
    EPWM_clearEventTriggerInterruptFlag(EPWM1_BASE);
}
```

## Debugging and Troubleshooting

### System Analyzer Integration

#### Enable System Analyzer

```javascript
// In .cfg file
var LoggingSetup = xdc.useModule('ti.uia.sysbios.LoggingSetup');
LoggingSetup.enableTaskProfiler = true;
LoggingSetup.enableContextAwareFunctionProfiler = true;
LoggingSetup.enableCPULoadLogging = true;
```

#### CPU Load Monitoring

```c
// Monitor CPU load
#include <ti/sysbios/utils/Load.h>

static void print_cpu_load(void)
{
    Load_Stat stat;
    Load_getGlobalSwiLoad(&stat);
    
    System_printf("CPU Load: %d%%, Peak: %d%%\n", 
                  stat.threadTime, stat.totalTime);
}
```

### Common Issues and Solutions

#### 1. Stack Overflow

**Symptoms**: System crash, erratic behavior, memory corruption

**Diagnosis**:
```c
// Enable stack checking
Task.checkStackFlag = true;
Task.enableIdleTask = true;

// Check stack usage periodically
static void check_all_stacks(void)
{
    Task_Handle task = Task_self();
    size_t unused = Task_getUnusedStackSize(task);
    size_t total = Task_getStackSize(task);
    
    if (unused < (total * 0.2)) {  // Less than 20% remaining
        System_printf("Stack warning: %d bytes remaining\n", unused);
    }
}
```

**Solution**: Increase stack size or optimize task code

#### 2. Priority Inversion

**Symptoms**: High-priority tasks blocked by low-priority tasks

**Diagnosis**: Use System Analyzer to trace task execution

**Solution**: Use priority inheritance mutexes
```c
// Create mutex with priority inheritance
var GateMutexPri = xdc.useModule('ti.sysbios.gates.GateMutexPri');
var mutex = GateMutexPri.create();
```

#### 3. Timing Violations

**Symptoms**: Control loop jitter, missed deadlines

**Diagnosis**:
```c
// Measure worst-case execution time
static uint32_t max_execution_time = 0;

static void measure_wcet(void)
{
    uint32_t start = Clock_getTicks();
    control_loop();
    uint32_t duration = Clock_getTicks() - start;
    
    if (duration > max_execution_time) {
        max_execution_time = duration;
        System_printf("New WCET: %d ticks\n", duration);
    }
}
```

**Solution**: Optimize algorithms, increase CPU frequency, or adjust task priorities

#### 4. Memory Leaks

**Symptoms**: Gradual performance degradation, heap exhaustion

**Diagnosis**:
```c
// Monitor heap usage
#include <xdc/runtime/Memory.h>

static void check_heap_usage(void)
{
    Memory_Stats stats;
    Memory_getStats(NULL, &stats);
    
    System_printf("Heap: %d bytes used, %d bytes free\n", 
                  stats.totalSize - stats.totalFreeSize, 
                  stats.totalFreeSize);
}
```

**Solution**: Review dynamic allocations, use static allocation where possible

### Debug Configuration

#### Debug Build Configuration

```javascript
// Enable debug features in .cfg file
BIOS.libType = BIOS.LibType_Debug;  // Use debug libraries
BIOS.assertsEnabled = true;         // Enable assertions
BIOS.logsEnabled = true;            // Enable logging

// Configure logging
var Diags = xdc.useModule('xdc.runtime.Diags');
var LoggerBuf = xdc.useModule('xdc.runtime.LoggerBuf');

// Create logger
var loggerBuf = LoggerBuf.create();
loggerBuf.numEntries = 256;  // 256 log entries
```

#### Runtime Debugging

```c
// Runtime assertions
#include <xdc/runtime/Assert.h>

static void validate_control_parameters(void)
{
    Assert_isTrue(pid_kp > 0.0f && pid_kp < 10.0f, NULL);
    Assert_isTrue(control_frequency > 1000, NULL);
}

// Runtime logging
#include <xdc/runtime/Log.h>

static void log_control_data(float voltage, float current)
{
    Log_info2("Control: V=%.2f, I=%.2f", 
              (IArg)(voltage * 100), (IArg)(current * 100));
}
```

This comprehensive TI-RTOS integration guide provides everything needed to successfully implement real-time applications with the MCU Middleware Framework on TI C2000 platforms.
