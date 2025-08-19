/**
 * @file app_config.h
 * @brief Application-specific configuration for motor_controller
 * @author Your Name
 * @date 2025-08-19
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "platform_config.h"

/* Application Information */
#define APP_NAME                "motor_controller"
#define APP_VERSION_MAJOR       1
#define APP_VERSION_MINOR       0
#define APP_VERSION_PATCH       0
#define APP_VERSION_STRING      "1.0.0"

/* Application-specific GPIO pins */
#if (CURRENT_PLATFORM == PLATFORM_STM32)
    #define APP_LED_PIN             13  /* PC13 for STM32G474 */
    #define APP_LED_PORT            HAL_GPIO_PORT_C
    #define APP_BUTTON_PIN          0   /* PA0 */
    #define APP_BUTTON_PORT         HAL_GPIO_PORT_A
#elif (CURRENT_PLATFORM == PLATFORM_TI_C2000)
    #define APP_LED_PIN             31  /* GPIO31 */
    #define APP_BUTTON_PIN          24  /* GPIO24 */
#endif

/* Application-specific UART settings */
#define APP_UART_INSTANCE           0
#define APP_UART_BAUDRATE          115200
#define APP_UART_BUFFER_SIZE       256

/* Application-specific timing */
#define APP_MAIN_LOOP_DELAY_MS     100
#define APP_HEARTBEAT_INTERVAL_MS  1000

/* Feature enables */
#define APP_ENABLE_UART            1
#define APP_ENABLE_GPIO            1
#define APP_ENABLE_ADC             0
#define APP_ENABLE_PWM             0
#define APP_ENABLE_SPI             0
#define APP_ENABLE_I2C             0

/* Debug settings */
#ifdef DEBUG
    #define APP_DEBUG_ENABLE       1
    #define APP_DEBUG_UART         APP_UART_INSTANCE
#else
    #define APP_DEBUG_ENABLE       0
#endif

/* Application-specific constants */
#define APP_MAX_RETRY_COUNT        3
#define APP_WATCHDOG_TIMEOUT_MS    5000

#endif /* APP_CONFIG_H */
