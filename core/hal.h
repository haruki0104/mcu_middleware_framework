/**
 * @file hal.h
 * @brief 硬體抽象層(HAL)統一接口定義
 * @version 1.0
 * @date 2024
 */

#ifndef HAL_H
#define HAL_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 錯誤碼定義 */
typedef enum {
    HAL_OK = 0,
    HAL_ERROR,
    HAL_BUSY,
    HAL_TIMEOUT,
    HAL_INVALID_PARAM
} hal_status_t;

/* GPIO 定義 */
typedef enum {
    HAL_GPIO_MODE_INPUT = 0,
    HAL_GPIO_MODE_OUTPUT,
    HAL_GPIO_MODE_AF,       // 複用功能
    HAL_GPIO_MODE_ANALOG
} hal_gpio_mode_t;

typedef enum {
    HAL_GPIO_PULL_NONE = 0,
    HAL_GPIO_PULL_UP,
    HAL_GPIO_PULL_DOWN
} hal_gpio_pull_t;

typedef struct {
    uint32_t pin;
    hal_gpio_mode_t mode;
    hal_gpio_pull_t pull;
    uint32_t speed;         // 輸出速度
} hal_gpio_config_t;

/* UART 定義 */
typedef struct {
    uint32_t baudrate;
    uint32_t databits;
    uint32_t stopbits;
    uint32_t parity;
} hal_uart_config_t;

/* SPI 定義 */
typedef enum {
    HAL_SPI_MODE_MASTER = 0,
    HAL_SPI_MODE_SLAVE
} hal_spi_mode_t;

typedef struct {
    hal_spi_mode_t mode;
    uint32_t baudrate;
    uint32_t datasize;      // 8 or 16 bits
    uint32_t cpol;          // Clock polarity
    uint32_t cpha;          // Clock phase
} hal_spi_config_t;

/* I2C 定義 */
typedef struct {
    uint32_t clockspeed;
    uint32_t addressing_mode; // 7-bit or 10-bit
} hal_i2c_config_t;

/* ADC 定義 */
typedef struct {
    uint32_t resolution;    // 12-bit, 16-bit etc.
    uint32_t sampling_time;
} hal_adc_config_t;

/* PWM 定義 */
typedef struct {
    uint32_t frequency;     // PWM頻率
    uint32_t duty_cycle;    // 佔空比 (0-100)
    bool polarity;          // 極性
} hal_pwm_config_t;

/* 系統相關 */
typedef struct {
    uint32_t sysclk_freq;   // 系統時鐘頻率
    uint32_t hclk_freq;     // AHB時鐘頻率
    uint32_t pclk_freq;     // APB時鐘頻率
} hal_system_clocks_t;

/* 統一API接口 */

/* 系統初始化 */
hal_status_t hal_system_init(void);
hal_status_t hal_system_clock_config(void);
void hal_system_get_clocks(hal_system_clocks_t *clocks);

/* GPIO 接口 */
hal_status_t hal_gpio_init(uint32_t gpio_port, const hal_gpio_config_t *config);
hal_status_t hal_gpio_write(uint32_t gpio_port, uint32_t pin, bool state);
bool hal_gpio_read(uint32_t gpio_port, uint32_t pin);
hal_status_t hal_gpio_toggle(uint32_t gpio_port, uint32_t pin);

/* UART 接口 */
hal_status_t hal_uart_init(uint32_t uart_instance, const hal_uart_config_t *config);
hal_status_t hal_uart_transmit(uint32_t uart_instance, const uint8_t *data, uint16_t size, uint32_t timeout);
hal_status_t hal_uart_receive(uint32_t uart_instance, uint8_t *data, uint16_t size, uint32_t timeout);

/* SPI 接口 */
hal_status_t hal_spi_init(uint32_t spi_instance, const hal_spi_config_t *config);
hal_status_t hal_spi_transmit(uint32_t spi_instance, const uint8_t *tx_data, uint16_t size, uint32_t timeout);
hal_status_t hal_spi_receive(uint32_t spi_instance, uint8_t *rx_data, uint16_t size, uint32_t timeout);
hal_status_t hal_spi_transmit_receive(uint32_t spi_instance, const uint8_t *tx_data, uint8_t *rx_data, uint16_t size, uint32_t timeout);

/* I2C 接口 */
hal_status_t hal_i2c_init(uint32_t i2c_instance, const hal_i2c_config_t *config);
hal_status_t hal_i2c_master_transmit(uint32_t i2c_instance, uint16_t dev_addr, const uint8_t *data, uint16_t size, uint32_t timeout);
hal_status_t hal_i2c_master_receive(uint32_t i2c_instance, uint16_t dev_addr, uint8_t *data, uint16_t size, uint32_t timeout);

/* ADC 接口 */
hal_status_t hal_adc_init(uint32_t adc_instance, const hal_adc_config_t *config);
hal_status_t hal_adc_start(uint32_t adc_instance);
hal_status_t hal_adc_stop(uint32_t adc_instance);
uint32_t hal_adc_read(uint32_t adc_instance, uint32_t channel);

/* PWM 接口 */
hal_status_t hal_pwm_init(uint32_t pwm_instance, const hal_pwm_config_t *config);
hal_status_t hal_pwm_start(uint32_t pwm_instance, uint32_t channel);
hal_status_t hal_pwm_stop(uint32_t pwm_instance, uint32_t channel);
hal_status_t hal_pwm_set_duty_cycle(uint32_t pwm_instance, uint32_t channel, uint32_t duty_cycle);

/* 延遲函數 */
void hal_delay_ms(uint32_t ms);
void hal_delay_us(uint32_t us);

/* 中斷控制 */
void hal_interrupt_enable(void);
void hal_interrupt_disable(void);

#ifdef __cplusplus
}
#endif

#endif /* HAL_H */
