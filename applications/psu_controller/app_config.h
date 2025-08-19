/**
 * @file app_config.h
 * @brief PSU Controller Application Configuration
 * @author MCU Middleware Framework
 * @date 2024
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "platform_config.h"

// Application version
#define APP_VERSION_MAJOR       1
#define APP_VERSION_MINOR       0
#define APP_VERSION_PATCH       0
#define APP_VERSION_STRING      "1.0.0"

// PSU Configuration
#define MAX_VOLTAGE_RAILS       4
#define MAX_ADC_CHANNELS        8
#define PWM_FREQUENCY_HZ        100000  // 100kHz switching frequency
#define CONTROL_LOOP_FREQ_HZ    10000   // 10kHz control loop
#define TELEMETRY_FREQ_HZ       10      // 10Hz telemetry update

// Protection Configuration
#define OVP_THRESHOLD_PERCENT   110     // Over-voltage protection at 110%
#define UVP_THRESHOLD_PERCENT   85      // Under-voltage protection at 85%
#define OCP_THRESHOLD_PERCENT   120     // Over-current protection at 120%
#define OTP_THRESHOLD_C         85      // Over-temperature protection at 85°C
#define FAULT_RECOVERY_DELAY_MS 5000    // 5 second fault recovery delay

// Control Parameters
#define PID_KP_DEFAULT          0.5f
#define PID_KI_DEFAULT          0.1f
#define PID_KD_DEFAULT          0.01f
#define SOFT_START_TIME_MS      100     // 100ms soft start time

// Hardware Configuration
#define VOLTAGE_DIVIDER_RATIO   10.0f   // Voltage divider for voltage sensing
#define CURRENT_SENSE_RESISTOR  0.01f   // Current sense resistor (10mΩ)
#define CURRENT_SENSE_GAIN      50.0f   // Current sense amplifier gain

// TI-RTOS Configuration
#ifdef USE_TI_RTOS
    #define CONTROL_TASK_PRIORITY   3
    #define TELEMETRY_TASK_PRIORITY 2
    #define COMM_TASK_PRIORITY      1
    #define CONTROL_TASK_STACK_SIZE 1024
    #define TELEMETRY_TASK_STACK_SIZE 512
    #define COMM_TASK_STACK_SIZE    512
    #define COMMAND_MAILBOX_SIZE    8
#endif

// Communication Configuration
#define UART_BAUDRATE           115200
#define UART_TIMEOUT_MS         1000
#define COMMAND_BUFFER_SIZE     128

// Safety Features
#define ENABLE_WATCHDOG         1
#define ENABLE_BROWNOUT_DETECT  1
#define ENABLE_FAULT_LOGGING    1
#define MAX_FAULT_LOG_ENTRIES   32

// Performance Optimization
#define ENABLE_FAST_ADC         1
#define ENABLE_DMA_ADC          1
#define ENABLE_PWM_DEADTIME     1
#define PWM_DEADTIME_NS         100     // 100ns deadtime

// Platform-specific optimizations for TI C2000
#if (CURRENT_PLATFORM == PLATFORM_TI_C2000)
    #define USE_TMU_MATH            1   // Use Trigonometric Math Unit
    #define USE_VCU_MATH            1   // Use Viterbi/Complex Math Unit
    #define ENABLE_FAST_INTERRUPT   1   // Fast interrupt response
    #define USE_CLA_PROCESSING      0   // Control Law Accelerator (optional)
    #define ADC_RESOLUTION_BITS     12  // 12-bit ADC resolution
    #define PWM_RESOLUTION_BITS     16  // 16-bit PWM resolution
    #define SYSTEM_CLOCK_MHZ        200 // 200MHz system clock
#endif

// Debug Configuration
#ifdef DEBUG
    #define PSU_DEBUG_ENABLED       1
    #define ENABLE_VERBOSE_LOGGING  1
    #define ENABLE_TELEMETRY_DUMP   1
    #define DEBUG_UART_CHANNEL      0
#else
    #define PSU_DEBUG_ENABLED       0
    #define ENABLE_VERBOSE_LOGGING  0
    #define ENABLE_TELEMETRY_DUMP   0
#endif

// Application-specific pin definitions (TI C2000)
#define PSU_RAIL0_PWM_PIN       0   // EPWM1A
#define PSU_RAIL1_PWM_PIN       1   // EPWM2A
#define PSU_RAIL2_PWM_PIN       2   // EPWM3A
#define PSU_RAIL3_PWM_PIN       3   // EPWM4A

#define PSU_RAIL0_ENABLE_PIN    0   // GPIO0
#define PSU_RAIL1_ENABLE_PIN    1   // GPIO1
#define PSU_RAIL2_ENABLE_PIN    2   // GPIO2
#define PSU_RAIL3_ENABLE_PIN    3   // GPIO3

#define PSU_FAULT_LED_PIN       4   // GPIO4
#define PSU_STATUS_LED_PIN      5   // GPIO5
#define PSU_ENABLE_SWITCH_PIN   6   // GPIO6

// ADC Channel Mapping
#define ADC_RAIL0_VOLTAGE_CH    0   // ADCINA0
#define ADC_RAIL0_CURRENT_CH    1   // ADCINA1
#define ADC_RAIL1_VOLTAGE_CH    2   // ADCINA2
#define ADC_RAIL1_CURRENT_CH    3   // ADCINA3
#define ADC_RAIL2_VOLTAGE_CH    4   // ADCINB0
#define ADC_RAIL2_CURRENT_CH    5   // ADCINB1
#define ADC_RAIL3_VOLTAGE_CH    6   // ADCINB2
#define ADC_RAIL3_CURRENT_CH    7   // ADCINB3
#define ADC_TEMPERATURE_CH      8   // ADCINB4
#define ADC_INPUT_VOLTAGE_CH    9   // ADCINB5

// Calibration Constants
#define VOLTAGE_CALIBRATION_OFFSET  0.0f
#define VOLTAGE_CALIBRATION_GAIN    1.0f
#define CURRENT_CALIBRATION_OFFSET  0.0f
#define CURRENT_CALIBRATION_GAIN    1.0f
#define TEMPERATURE_CALIBRATION_OFFSET 0.0f
#define TEMPERATURE_CALIBRATION_GAIN   1.0f

// Power Supply Specifications
#define INPUT_VOLTAGE_MIN       18.0f   // Minimum input voltage (V)
#define INPUT_VOLTAGE_MAX       30.0f   // Maximum input voltage (V)
#define INPUT_VOLTAGE_NOMINAL   24.0f   // Nominal input voltage (V)

// Rail Specifications
#define RAIL0_VOLTAGE_NOMINAL   12.0f   // 12V rail
#define RAIL0_CURRENT_MAX       10.0f   // 10A maximum
#define RAIL1_VOLTAGE_NOMINAL   5.0f    // 5V rail
#define RAIL1_CURRENT_MAX       5.0f    // 5A maximum
#define RAIL2_VOLTAGE_NOMINAL   3.3f    // 3.3V rail
#define RAIL2_CURRENT_MAX       3.0f    // 3A maximum
#define RAIL3_VOLTAGE_NOMINAL   -12.0f  // -12V rail
#define RAIL3_CURRENT_MAX       1.0f    // 1A maximum

// Efficiency and Thermal Management
#define TARGET_EFFICIENCY_PERCENT   90  // Target efficiency
#define FAN_CONTROL_TEMP_C         60  // Fan control temperature
#define THERMAL_SHUTDOWN_TEMP_C    100 // Thermal shutdown temperature

// Communication Protocols
#define ENABLE_UART_INTERFACE   1
#define ENABLE_CAN_INTERFACE    0   // Optional CAN interface
#define ENABLE_I2C_INTERFACE    0   // Optional I2C interface
#define ENABLE_SPI_INTERFACE    0   // Optional SPI interface

// Data Logging
#define ENABLE_DATA_LOGGING     1
#define LOG_BUFFER_SIZE         256
#define LOG_INTERVAL_MS         1000    // 1 second logging interval

// Remote Monitoring
#define ENABLE_REMOTE_MONITORING    0
#define REMOTE_UPDATE_INTERVAL_MS   5000    // 5 second remote update

// Configuration Profiles
#ifdef PSU_CONFIG_BASIC
    #define MAX_VOLTAGE_RAILS   2
    #define CONTROL_LOOP_FREQ_HZ 5000
    #define ENABLE_ADVANCED_PROTECTION 0
#elif defined(PSU_CONFIG_ADVANCED)
    #define MAX_VOLTAGE_RAILS   4
    #define CONTROL_LOOP_FREQ_HZ 10000
    #define ENABLE_ADVANCED_PROTECTION 1
    #define ENABLE_PREDICTIVE_CONTROL 1
#elif defined(PSU_CONFIG_INDUSTRIAL)
    #define MAX_VOLTAGE_RAILS   4
    #define CONTROL_LOOP_FREQ_HZ 20000
    #define ENABLE_ADVANCED_PROTECTION 1
    #define ENABLE_REDUNDANCY 1
    #define ENABLE_FAULT_TOLERANCE 1
#endif

// Memory Configuration
#define PSU_RAM_USAGE_KB        8       // Estimated RAM usage
#define PSU_FLASH_USAGE_KB      64      // Estimated Flash usage

// Performance Metrics
#define MAX_CONTROL_LOOP_TIME_US    50  // Maximum control loop execution time
#define MAX_INTERRUPT_LATENCY_US    5   // Maximum interrupt latency

#endif /* APP_CONFIG_H */
