/**
 * @file app_config.h
 * @brief Data Logger Application Configuration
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

// Application-specific configurations
#define DATA_LOGGER_BUFFER_SIZE         1024
#define DATA_LOGGER_MAX_SENSORS         8
#define DATA_LOGGER_SAMPLE_RATE_HZ      10
#define DATA_LOGGER_UART_BAUDRATE       115200

// Feature flags
#define ENABLE_REAL_TIME_PRINT          1
#define ENABLE_PERIODIC_STATUS          0
#define ENABLE_DATA_COMPRESSION         0
#define ENABLE_CHECKSUM_VALIDATION      1

// Sensor configuration
#define SENSOR_ADC_CHANNELS             3
#define SENSOR_I2C_DEVICES              2
#define SENSOR_DIGITAL_INPUTS           3

// Communication settings
#define UART_COMMAND_BUFFER_SIZE        64
#define UART_TIMEOUT_MS                 100

// Memory allocation
#define LOG_ENTRY_SIZE                  32
#define CIRCULAR_BUFFER_ENTRIES         (DATA_LOGGER_BUFFER_SIZE / LOG_ENTRY_SIZE)

// Timing configuration
#define MAIN_LOOP_DELAY_MS              10
#define SENSOR_SAMPLE_INTERVAL_MS       100
#define STATUS_REPORT_INTERVAL_MS       10000

// Platform-specific optimizations
#if (CURRENT_PLATFORM == PLATFORM_STM32)
    #define USE_DMA_FOR_ADC             1
    #define USE_INTERRUPT_UART          1
    #define ENABLE_LOW_POWER_MODE       0
#elif (CURRENT_PLATFORM == PLATFORM_TI_C2000)
    #define USE_FAST_ADC_CONVERSION     1
    #define ENABLE_TMU_CALCULATIONS     1
    #define USE_OPTIMIZED_MATH          1
#endif

// Debug configuration
#ifdef DEBUG
    #define DATA_LOGGER_DEBUG           1
    #define ENABLE_VERBOSE_LOGGING      1
#else
    #define DATA_LOGGER_DEBUG           0
    #define ENABLE_VERBOSE_LOGGING      0
#endif

// Error handling
#define MAX_SENSOR_READ_RETRIES         3
#define SENSOR_ERROR_THRESHOLD          5
#define AUTO_RECOVERY_ENABLED           1

#endif /* APP_CONFIG_H */
