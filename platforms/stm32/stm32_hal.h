/**
 * @file stm32_hal.h
 * @brief STM32系列MCU硬體抽象層實現
 * @version 1.0
 * @date 2024
 */

#ifndef STM32_HAL_H
#define STM32_HAL_H

#include "hal.h"

/* STM32 特定包含文件 */
#ifdef STM32G474xx
#include "stm32g4xx_hal.h"
#include "stm32g4xx_hal_gpio.h"
#include "stm32g4xx_hal_uart.h"
#include "stm32g4xx_hal_spi.h"
#include "stm32g4xx_hal_i2c.h"
#include "stm32g4xx_hal_adc.h"
#include "stm32g4xx_hal_tim.h"
#elif defined(STM32)
#include "stm32_hal_generic.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* STM32 特定定義 */

/* GPIO 端口映射 */
#define STM32_GPIO_PORT_A       0
#define STM32_GPIO_PORT_B       1
#define STM32_GPIO_PORT_C       2
#define STM32_GPIO_PORT_D       3
#define STM32_GPIO_PORT_E       4
#define STM32_GPIO_PORT_F       5
#define STM32_GPIO_PORT_G       6

/* UART 實例映射 */
#define STM32_UART_1            0
#define STM32_UART_2            1
#define STM32_UART_3            2
#define STM32_UART_4            3

/* SPI 實例映射 */
#define STM32_SPI_1             0
#define STM32_SPI_2             1
#define STM32_SPI_3             2
#define STM32_SPI_4             3

/* I2C 實例映射 */
#define STM32_I2C_1             0
#define STM32_I2C_2             1
#define STM32_I2C_3             2
#define STM32_I2C_4             3

/* ADC 實例映射 */
#define STM32_ADC_1             0
#define STM32_ADC_2             1

/* PWM (Timer) 實例映射 */
#define STM32_TIM_1             0
#define STM32_TIM_2             1
#define STM32_TIM_3             2
#define STM32_TIM_4             3
#define STM32_TIM_5             4
#define STM32_TIM_6             5
#define STM32_TIM_7             6
#define STM32_TIM_8             7

/* STM32 特定結構體 */
typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    GPIO_InitTypeDef init;
} stm32_gpio_handle_t;

typedef struct {
    UART_HandleTypeDef handle;
    uint32_t instance;
} stm32_uart_handle_t;

typedef struct {
    SPI_HandleTypeDef handle;
    uint32_t instance;
} stm32_spi_handle_t;

typedef struct {
    I2C_HandleTypeDef handle;
    uint32_t instance;
} stm32_i2c_handle_t;

typedef struct {
    ADC_HandleTypeDef handle;
    uint32_t instance;
    uint32_t channel;
} stm32_adc_handle_t;

typedef struct {
    TIM_HandleTypeDef handle;
    uint32_t instance;
    uint32_t channel;
} stm32_pwm_handle_t;

/* STM32 平台特定函數 */

/* 系統初始化 */
hal_status_t stm32_system_init(void);
hal_status_t stm32_system_clock_config(void);
void stm32_system_get_clocks(hal_system_clocks_t *clocks);

/* GPIO 函數 */
hal_status_t stm32_gpio_init(uint32_t gpio_port, const hal_gpio_config_t *config);
hal_status_t stm32_gpio_write(uint32_t gpio_port, uint32_t pin, bool state);
bool stm32_gpio_read(uint32_t gpio_port, uint32_t pin);
hal_status_t stm32_gpio_toggle(uint32_t gpio_port, uint32_t pin);

/* UART 函數 */
hal_status_t stm32_uart_init(uint32_t uart_instance, const hal_uart_config_t *config);
hal_status_t stm32_uart_transmit(uint32_t uart_instance, const uint8_t *data, uint16_t size, uint32_t timeout);
hal_status_t stm32_uart_receive(uint32_t uart_instance, uint8_t *data, uint16_t size, uint32_t timeout);

/* SPI 函數 */
hal_status_t stm32_spi_init(uint32_t spi_instance, const hal_spi_config_t *config);
hal_status_t stm32_spi_transmit(uint32_t spi_instance, const uint8_t *tx_data, uint16_t size, uint32_t timeout);
hal_status_t stm32_spi_receive(uint32_t spi_instance, uint8_t *rx_data, uint16_t size, uint32_t timeout);
hal_status_t stm32_spi_transmit_receive(uint32_t spi_instance, const uint8_t *tx_data, uint8_t *rx_data, uint16_t size, uint32_t timeout);

/* I2C 函數 */
hal_status_t stm32_i2c_init(uint32_t i2c_instance, const hal_i2c_config_t *config);
hal_status_t stm32_i2c_master_transmit(uint32_t i2c_instance, uint16_t dev_addr, const uint8_t *data, uint16_t size, uint32_t timeout);
hal_status_t stm32_i2c_master_receive(uint32_t i2c_instance, uint16_t dev_addr, uint8_t *data, uint16_t size, uint32_t timeout);

/* ADC 函數 */
hal_status_t stm32_adc_init(uint32_t adc_instance, const hal_adc_config_t *config);
hal_status_t stm32_adc_start(uint32_t adc_instance);
hal_status_t stm32_adc_stop(uint32_t adc_instance);
uint32_t stm32_adc_read(uint32_t adc_instance, uint32_t channel);

/* PWM 函數 */
hal_status_t stm32_pwm_init(uint32_t pwm_instance, const hal_pwm_config_t *config);
hal_status_t stm32_pwm_start(uint32_t pwm_instance, uint32_t channel);
hal_status_t stm32_pwm_stop(uint32_t pwm_instance, uint32_t channel);
hal_status_t stm32_pwm_set_duty_cycle(uint32_t pwm_instance, uint32_t channel, uint32_t duty_cycle);

/* 延遲函數 */
void stm32_delay_ms(uint32_t ms);
void stm32_delay_us(uint32_t us);

/* 中斷控制 */
void stm32_interrupt_enable(void);
void stm32_interrupt_disable(void);

/* 工具函數 */
GPIO_TypeDef* stm32_get_gpio_port(uint32_t port_num);
uint32_t stm32_get_gpio_pin(uint32_t pin_num);
UART_HandleTypeDef* stm32_get_uart_handle(uint32_t uart_instance);
SPI_HandleTypeDef* stm32_get_spi_handle(uint32_t spi_instance);
I2C_HandleTypeDef* stm32_get_i2c_handle(uint32_t i2c_instance);
ADC_HandleTypeDef* stm32_get_adc_handle(uint32_t adc_instance);
TIM_HandleTypeDef* stm32_get_tim_handle(uint32_t tim_instance);

/* HAL狀態轉換函數 */
hal_status_t stm32_hal_status_convert(HAL_StatusTypeDef stm32_status);

#ifdef __cplusplus
}
#endif

#endif /* STM32_HAL_H */
