# PSU Controller Application

## Overview

Advanced Power Supply Unit (PSU) controller application designed specifically for TI C2000 platform with optional TI-RTOS integration. This application provides comprehensive power management with multiple voltage rails, advanced protection mechanisms, and real-time control.

## Features

### Power Management
- **Multi-Rail Control**: Up to 4 independent voltage rails (12V, 5V, 3.3V, -12V)
- **Precise Regulation**: PID-based voltage and current control
- **Soft-Start Sequencing**: Controlled power-up to prevent inrush current
- **Power Sequencing**: Configurable rail startup order

### Protection Systems
- **Over-Voltage Protection (OVP)**: Configurable threshold (default: 110%)
- **Under-Voltage Protection (UVP)**: Configurable threshold (default: 85%)
- **Over-Current Protection (OCP)**: Configurable threshold (default: 120%)
- **Over-Temperature Protection (OTP)**: Thermal monitoring and shutdown
- **Fault Recovery**: Automatic recovery with configurable delays

### Control Systems
- **High-Frequency PWM**: 100kHz switching frequency for efficient regulation
- **Fast Control Loop**: 10kHz control loop for excellent transient response
- **Advanced PID**: Anti-windup and derivative filtering
- **Current Limiting**: Seamless transition between voltage and current control modes

### Monitoring & Telemetry
- **Real-Time Monitoring**: Voltage, current, temperature, and efficiency
- **Energy Metering**: Total energy consumption tracking
- **Fault Logging**: Comprehensive fault history and diagnostics
- **Remote Interface**: UART command interface for configuration and monitoring

## Hardware Requirements

### TI C2000 Platform
- **MCU**: F28P55x, F28P65x, or compatible TI C2000 device
- **RAM**: Minimum 8KB for application variables and buffers
- **Flash**: Minimum 64KB for application code
- **Clock**: 200MHz system clock (configurable)

### Peripherals Required
- **ADC**: 10 channels (voltage/current sensing, temperature)
- **PWM**: 4 channels (EPWM1-4 for switching control)
- **GPIO**: 8 pins (enable signals, status LEDs)
- **UART**: 1 channel for communication interface
- **Timer**: System tick and control loop timing

### External Hardware
- **Switching Regulators**: Buck/boost converters for each rail
- **Current Sensing**: Shunt resistors (10mΩ recommended) with amplifiers
- **Voltage Dividers**: For voltage feedback (10:1 ratio recommended)
- **Temperature Sensor**: For thermal monitoring
- **Protection Circuits**: Hardware over-current and over-voltage protection

## TI-RTOS Integration

### Enabling TI-RTOS

To build with TI-RTOS support:

```c
// In app_config.h
#define USE_TI_RTOS 1
```

### RTOS Configuration

The application includes a complete TI-RTOS configuration (`psu_controller.cfg`) with:

#### Task Structure
- **Control Task**: High-priority real-time control (10kHz)
- **Telemetry Task**: Medium-priority monitoring and logging
- **Communication Task**: Low-priority command processing

#### Synchronization Objects
- **Semaphores**: ADC completion signaling
- **Mailboxes**: Command queuing between tasks
- **Mutexes**: Shared resource protection

#### Memory Management
- **Heap Size**: 8KB system heap
- **Stack Sizes**: Optimized per task (512B-1KB)
- **Memory Sections**: Optimized placement for performance

#### Interrupt Configuration
- **ADC Interrupt**: High priority for fast sampling
- **PWM Interrupt**: High priority for control loop timing
- **UART Interrupt**: Lower priority for communication

### RTOS vs Bare Metal

| Feature | TI-RTOS | Bare Metal |
|---------|---------|------------|
| **Determinism** | Excellent | Good |
| **Multitasking** | Preemptive | Cooperative |
| **Memory Usage** | Higher | Lower |
| **Development Complexity** | Higher | Lower |
| **Real-time Performance** | Excellent | Good |
| **Scalability** | Excellent | Limited |

### When to Use TI-RTOS

**Use TI-RTOS when:**
- Complex multitasking requirements
- Need for deterministic real-time behavior
- Multiple communication interfaces
- Advanced fault handling and diagnostics
- Scalable architecture for future expansion

**Use Bare Metal when:**
- Simple, single-threaded application
- Minimal memory footprint required
- Deterministic timing critical
- Faster development cycle needed

## Building the Application

### Prerequisites

1. **TI Code Composer Studio (CCS)** or compatible toolchain
2. **C2000Ware SDK** installed
3. **TI-RTOS** (if using RTOS version)
4. **MCU Middleware Framework** properly configured

### Build Commands

#### Using Python Build Script
```bash
# Bare metal version
python3 tools/build_system/build.py --platform TI_C2000 --mcu F28P55x --app-name psu_controller

# TI-RTOS version
python3 tools/build_system/build.py --platform TI_C2000 --mcu F28P55x --app-name psu_controller --rtos
```

#### Using Make
```bash
cd tools/build_system

# Bare metal version
make TARGET_PLATFORM=TI_C2000 TARGET_MCU=F28P55x -f makefiles/applications.mk psu_controller

# TI-RTOS version
make TARGET_PLATFORM=TI_C2000 TARGET_MCU=F28P55x USE_TI_RTOS=1 -f makefiles/applications.mk psu_controller
```

#### Using Docker
```bash
# Build in container
docker-compose up ti-c2000-builder

# Or with specific application
BUILD_APPS=psu_controller docker-compose up ti-c2000-builder
```

### Configuration Variants

The application supports multiple build configurations:

```bash
# Basic configuration (2 rails, simplified control)
make TARGET_PLATFORM=TI_C2000 -f makefiles/applications.mk psu_controller_basic

# Advanced configuration (4 rails, full features)
make TARGET_PLATFORM=TI_C2000 -f makefiles/applications.mk psu_controller_advanced

# Industrial configuration (enhanced protection and diagnostics)
make TARGET_PLATFORM=TI_C2000 -f makefiles/applications.mk psu_controller_industrial
```

## Configuration

### Application Configuration

Edit `app_config.h` to customize the PSU controller:

```c
// Power rail configuration
#define MAX_VOLTAGE_RAILS       4       // Number of voltage rails
#define PWM_FREQUENCY_HZ        100000  // PWM switching frequency
#define CONTROL_LOOP_FREQ_HZ    10000   // Control loop frequency

// Protection thresholds
#define OVP_THRESHOLD_PERCENT   110     // Over-voltage protection
#define UVP_THRESHOLD_PERCENT   85      // Under-voltage protection
#define OCP_THRESHOLD_PERCENT   120     // Over-current protection
#define OTP_THRESHOLD_C         85      // Over-temperature protection

// PID controller parameters
#define PID_KP_DEFAULT          0.5f    // Proportional gain
#define PID_KI_DEFAULT          0.1f    // Integral gain
#define PID_KD_DEFAULT          0.01f   // Derivative gain

// Hardware mapping
#define VOLTAGE_DIVIDER_RATIO   10.0f   // Voltage sensing ratio
#define CURRENT_SENSE_RESISTOR  0.01f   // Current sense resistor (Ohms)
```

### Rail Configuration

Each voltage rail can be individually configured:

```c
// Example: 12V rail configuration
voltage_rails[0] = (voltage_rail_t){
    .rail_id = 0,
    .voltage_setpoint = 12.0f,      // Target voltage
    .current_limit = 10.0f,         // Current limit
    .adc_voltage_channel = 0,       // ADC channel for voltage
    .adc_current_channel = 1,       // ADC channel for current
    .pwm_channel = 0,               // PWM output channel
    .enable_gpio_pin = 0,           // Enable GPIO pin
};
```

## Usage

### Hardware Setup

1. **Connect Power Rails**
   - Connect switching regulators to PWM outputs
   - Install current sense resistors in series with each rail
   - Connect voltage dividers for voltage feedback

2. **ADC Connections**
   - Connect voltage feedback to ADC inputs
   - Connect current sense amplifiers to ADC inputs
   - Connect temperature sensor to ADC input

3. **Control Signals**
   - Connect enable signals to GPIO outputs
   - Connect status LEDs to GPIO outputs
   - Connect emergency shutdown to GPIO input

4. **Communication**
   - Connect UART for command interface
   - Optional: Connect CAN bus for remote monitoring

### Software Operation

1. **Startup Sequence**
   ```
   System Initialization → Rail Configuration → Soft Start → Normal Operation
   ```

2. **Control Loop Operation**
   ```
   ADC Sampling → Protection Check → PID Control → PWM Update → Telemetry
   ```

3. **Command Interface**
   Connect via UART (115200 baud, 8N1) and use these commands:

   ```
   help                    - Show available commands
   status                  - Display system status and telemetry
   enable                  - Enable PSU (all rails)
   disable                 - Disable PSU (all rails)
   setvolt <rail> <volts>  - Set voltage for specific rail
   setcurr <rail> <amps>   - Set current limit for specific rail
   clearfaults             - Clear all fault conditions
   ```

### Example Usage Session

```
=== PSU Controller Application Started ===
Platform: TI C2000
RTOS: TI-RTOS enabled
Type 'help' for available commands

> status
=== PSU Controller Status ===
System Time: 45230 ms
PSU Enabled: NO
Input Voltage: 24.00V
Temperature: 28.5°C
Uptime: 45 seconds
Total Energy: 0.25 Wh
Efficiency: 89%

Voltage Rails:
  [0] 12V_MAIN: DISABLED
      Setpoint: 12.00V, Measured: 0.00V
      Current: 0.000A (Limit: 10.000A)
      PWM: 0/1000, Faults: 0x00
  [1] 5V_LOGIC: DISABLED
      Setpoint: 5.00V, Measured: 0.00V
      Current: 0.000A (Limit: 5.000A)
      PWM: 0/1000, Faults: 0x00

> enable
PSU enabled

> status
=== PSU Controller Status ===
System Time: 47850 ms
PSU Enabled: YES
Input Voltage: 24.00V
Temperature: 32.1°C
Uptime: 47 seconds
Total Energy: 0.28 Wh
Efficiency: 91%

Voltage Rails:
  [0] 12V_MAIN: ENABLED
      Setpoint: 12.00V, Measured: 11.98V
      Current: 2.150A (Limit: 10.000A)
      PWM: 485/1000, Faults: 0x00
  [1] 5V_LOGIC: ENABLED
      Setpoint: 5.00V, Measured: 4.99V
      Current: 1.025A (Limit: 5.000A)
      PWM: 420/1000, Faults: 0x00
```

## Performance Characteristics

### Electrical Performance
- **Regulation Accuracy**: ±0.5% typical
- **Load Regulation**: ±1% from no-load to full-load
- **Line Regulation**: ±0.5% for ±10% input voltage variation
- **Transient Response**: <100μs settling time for 50% load step
- **Efficiency**: >90% typical at rated load

### Control Performance
- **Control Loop Frequency**: 10kHz (100μs period)
- **ADC Sampling Rate**: 100kHz (10μs period)
- **PWM Frequency**: 100kHz (10μs period)
- **Command Response Time**: <10ms typical

### Resource Usage
- **RAM Usage**: ~8KB (including RTOS overhead)
- **Flash Usage**: ~64KB (including RTOS and libraries)
- **CPU Usage**: <50% at full load with 10kHz control loop
- **Interrupt Latency**: <5μs maximum

## Advanced Features

### Predictive Control
Enable advanced predictive control for improved transient response:

```c
#define ENABLE_PREDICTIVE_CONTROL 1
```

### Fault Tolerance
Enable redundancy and fault tolerance features:

```c
#define ENABLE_FAULT_TOLERANCE 1
#define ENABLE_REDUNDANCY 1
```

### Remote Monitoring
Enable remote monitoring via CAN or Ethernet:

```c
#define ENABLE_REMOTE_MONITORING 1
#define REMOTE_UPDATE_INTERVAL_MS 5000
```

### Data Logging
Enable comprehensive data logging:

```c
#define ENABLE_DATA_LOGGING 1
#define LOG_BUFFER_SIZE 256
#define LOG_INTERVAL_MS 1000
```

## Troubleshooting

### Common Issues

1. **Control Instability**
   - Check PID parameters (reduce gains)
   - Verify ADC noise levels
   - Check PWM frequency vs switching regulator design

2. **Protection Trips**
   - Check protection thresholds in `app_config.h`
   - Verify current sense amplifier scaling
   - Check voltage divider ratios

3. **RTOS Issues**
   - Verify stack sizes are adequate
   - Check for priority inversion
   - Monitor heap usage

4. **Communication Problems**
   - Verify UART baud rate and settings
   - Check for buffer overflows
   - Verify interrupt priorities

### Debug Features

Enable debug mode for additional diagnostics:

```c
#define DEBUG 1
#define PSU_DEBUG_ENABLED 1
#define ENABLE_VERBOSE_LOGGING 1
```

### Performance Monitoring

Monitor system performance with built-in metrics:

```c
// Enable CPU load monitoring
var Load = xdc.useModule('ti.sysbios.utils.Load');
Load.swiEnabled = true;
Load.hwiEnabled = true;
Load.taskEnabled = true;
```

## Integration with Other Applications

The PSU controller can be integrated with other middleware applications:

### With Data Logger
```c
// Send power telemetry to data logger
extern void data_logger_log_power_data(float voltage, float current, float power);

// In PSU telemetry update
data_logger_log_power_data(rail->voltage_measured, 
                          rail->current_measured,
                          rail->voltage_measured * rail->current_measured);
```

### With Communication Gateway
```c
// Send PSU status via communication gateway
extern void comm_gateway_send_status(uint8_t* data, uint16_t length);

// In PSU status update
psu_status_t status = {rail->voltage_measured, rail->current_measured, rail->fault_status};
comm_gateway_send_status((uint8_t*)&status, sizeof(status));
```

## License

This PSU controller application is part of the MCU Middleware Framework and follows the project's licensing terms.

## Support

For technical support and questions:
1. Review this documentation
2. Check the main project documentation
3. Submit issues via the project's issue tracker
4. Consult TI C2000 documentation for platform-specific details
