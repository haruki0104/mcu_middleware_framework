/**
 * @file app_config.h
 * @brief Communication Gateway Application Configuration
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

// Communication configuration
#define MAX_CONNECTIONS         8
#define MAX_MESSAGE_SIZE        256
#define MESSAGE_QUEUE_SIZE      32
#define ROUTING_TABLE_SIZE      16

// Protocol support
#define ENABLE_UART_PROTOCOL    1
#define ENABLE_SPI_PROTOCOL     1
#define ENABLE_I2C_PROTOCOL     1
#define ENABLE_ETHERNET         0  // Platform dependent
#define ENABLE_CAN_PROTOCOL     0  // Platform dependent

// Timing configuration
#define POLL_INTERVAL_MS        50   // 20Hz polling rate
#define STATUS_REPORT_INTERVAL  30000  // 30 seconds
#define CONNECTION_TIMEOUT_MS   5000   // 5 second timeout

// Buffer sizes
#define UART_BUFFER_SIZE        256
#define SPI_BUFFER_SIZE         128
#define I2C_BUFFER_SIZE         64
#define COMMAND_BUFFER_SIZE     64

// UART configuration
#define CONSOLE_UART_CHANNEL    0
#define DEVICE_UART_CHANNEL     1
#define UART_BAUDRATE           115200
#define UART_TIMEOUT_MS         1000

// SPI configuration
#define SPI_CLOCK_SPEED         1000000  // 1MHz
#define SPI_TIMEOUT_MS          100

// I2C configuration
#define I2C_CLOCK_SPEED         100000   // 100kHz
#define I2C_TIMEOUT_MS          100
#define I2C_OWN_ADDRESS         0x30

// Message handling
#define MAX_RETRIES             3
#define RETRY_DELAY_MS          100
#define MESSAGE_TIMEOUT_MS      5000

// Debug configuration
#ifdef DEBUG
    #define DEBUG_MESSAGES      1
    #define DEBUG_ROUTING       1
    #define VERBOSE_STATUS      1
#else
    #define DEBUG_MESSAGES      0
    #define DEBUG_ROUTING       0
    #define VERBOSE_STATUS      0
#endif

// Platform-specific features
#if (CURRENT_PLATFORM == PLATFORM_STM32)
    #define ENABLE_DMA_UART     1
    #define ENABLE_DMA_SPI      1
    #define ENABLE_INTERRUPT    1
    #define USE_FREERTOS        0
#elif (CURRENT_PLATFORM == PLATFORM_TI_C2000)
    #define ENABLE_FAST_SCI     1
    #define ENABLE_FAST_SPI     1
    #define USE_INTERRUPTS      1
    #define ENABLE_CAN          1
#endif

// Error handling
#define MAX_ERROR_COUNT         10
#define ERROR_RECOVERY_ENABLED  1
#define AUTO_RECONNECT_ENABLED  1

// Performance tuning
#define ENABLE_MESSAGE_STATS    1
#define ENABLE_PERFORMANCE_LOG  0
#define OPTIMIZE_FOR_SPEED      1

#endif /* APP_CONFIG_H */
