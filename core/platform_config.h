/**
 * @file platform_config.h
 * @brief 平台配置定義
 * @version 1.0
 * @date 2024
 */

#ifndef PLATFORM_CONFIG_H
#define PLATFORM_CONFIG_H

/* 平台識別 */
#define PLATFORM_TI_C2000       1
#define PLATFORM_STM32          2

/* 根據編譯器預定義宏來識別平台 */
#if defined(__TMS320C28XX__)
    #define CURRENT_PLATFORM    PLATFORM_TI_C2000
    #define PLATFORM_NAME       "TI C2000"
#elif defined(STM32G474xx) || defined(STM32)
    #define CURRENT_PLATFORM    PLATFORM_STM32
    #define PLATFORM_NAME       "STM32"
#else
    #error "Unsupported platform! Please define the target MCU."
#endif

/* 平台特定的包含文件 */
#if (CURRENT_PLATFORM == PLATFORM_TI_C2000)
    #include "ti_c2000_hal.h"
#elif (CURRENT_PLATFORM == PLATFORM_STM32)
    #include "stm32_hal.h"
#endif

/* 通用配置 */
#ifndef HAL_MAX_TIMEOUT
#define HAL_MAX_TIMEOUT         0xFFFFFFFFU
#endif

#ifndef HAL_DEFAULT_TIMEOUT
#define HAL_DEFAULT_TIMEOUT     5000U  /* 5 seconds */
#endif

/* GPIO 配置 */
#ifndef HAL_GPIO_MAX_PINS
#define HAL_GPIO_MAX_PINS       16
#endif

/* UART 配置 */
#ifndef HAL_UART_MAX_INSTANCES
#define HAL_UART_MAX_INSTANCES  4
#endif

/* SPI 配置 */
#ifndef HAL_SPI_MAX_INSTANCES
#define HAL_SPI_MAX_INSTANCES   4
#endif

/* I2C 配置 */
#ifndef HAL_I2C_MAX_INSTANCES
#define HAL_I2C_MAX_INSTANCES   4
#endif

/* ADC 配置 */
#ifndef HAL_ADC_MAX_INSTANCES
#define HAL_ADC_MAX_INSTANCES   2
#endif

#ifndef HAL_ADC_MAX_CHANNELS
#define HAL_ADC_MAX_CHANNELS    16
#endif

/* PWM 配置 */
#ifndef HAL_PWM_MAX_INSTANCES
#define HAL_PWM_MAX_INSTANCES   8
#endif

#ifndef HAL_PWM_MAX_CHANNELS
#define HAL_PWM_MAX_CHANNELS    4
#endif

/* 調試配置 */
#ifdef DEBUG
    #define HAL_DEBUG_ENABLE    1
#else
    #define HAL_DEBUG_ENABLE    0
#endif

/* 平台特定的參數映射 */
#if (CURRENT_PLATFORM == PLATFORM_TI_C2000)
    /* TI C2000 特定定義 */
    #define HAL_SYSCLK_MAX_FREQ     200000000UL  /* 200MHz */
    #define HAL_GPIO_PORT_A         0
    #define HAL_GPIO_PORT_B         1
    
#elif (CURRENT_PLATFORM == PLATFORM_STM32)
    /* STM32 特定定義 */
    #define HAL_SYSCLK_MAX_FREQ     170000000UL  /* 170MHz for STM32G474 */
    #define HAL_GPIO_PORT_A         0
    #define HAL_GPIO_PORT_B         1
    #define HAL_GPIO_PORT_C         2
    #define HAL_GPIO_PORT_D         3
    #define HAL_GPIO_PORT_E         4
    #define HAL_GPIO_PORT_F         5
    #define HAL_GPIO_PORT_G         6
#endif

/* 版本資訊 */
#define HAL_VERSION_MAJOR       1
#define HAL_VERSION_MINOR       0
#define HAL_VERSION_PATCH       0

#define HAL_VERSION_STRING      "1.0.0"

/* 功能開關 */
#ifndef HAL_UART_ENABLE
#define HAL_UART_ENABLE         1
#endif

#ifndef HAL_SPI_ENABLE
#define HAL_SPI_ENABLE          1
#endif

#ifndef HAL_I2C_ENABLE
#define HAL_I2C_ENABLE          1
#endif

#ifndef HAL_ADC_ENABLE
#define HAL_ADC_ENABLE          1
#endif

#ifndef HAL_PWM_ENABLE
#define HAL_PWM_ENABLE          1
#endif

#endif /* PLATFORM_CONFIG_H */
