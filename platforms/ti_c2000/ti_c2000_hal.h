/**
 * @file ti_c2000_hal.h
 * @brief TI C2000系列MCU硬體抽象層實現
 * @version 1.0
 * @date 2024
 */

#ifndef TI_C2000_HAL_H
#define TI_C2000_HAL_H

#include "hal.h"

/* TI C2000 特定包含文件 */
#ifdef __TMS320C28XX__
#include "F28x_Project.h"
#include "driverlib.h"
#include "device.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* TI C2000 特定定義 */

/* GPIO 映射 */
#define TI_GPIO_PORT_A          0
#define TI_GPIO_PORT_B          32
#define TI_GPIO_PORT_C          64
#define TI_GPIO_PORT_D          96

/* UART 實例映射 */
#define TI_UART_A               SCIA_BASE
#define TI_UART_B               SCIB_BASE
#define TI_UART_C               SCIC_BASE

/* SPI 實例映射 */
#define TI_SPI_A                SPIA_BASE
#define TI_SPI_B                SPIB_BASE
#define TI_SPI_C                SPIC_BASE

/* I2C 實例映射 */
#define TI_I2C_A                I2CA_BASE
#define TI_I2C_B                I2CB_BASE

/* ADC 實例映射 */
#define TI_ADC_A                ADCA_BASE
#define TI_ADC_B                ADCB_BASE
#define TI_ADC_C                ADCC_BASE

/* PWM (ePWM) 實例映射 */
#define TI_PWM_1                EPWM1_BASE
#define TI_PWM_2                EPWM2_BASE
#define TI_PWM_3                EPWM3_BASE
#define TI_PWM_4                EPWM4_BASE
#define TI_PWM_5                EPWM5_BASE
#define TI_PWM_6                EPWM6_BASE
#define TI_PWM_7                EPWM7_BASE
#define TI_PWM_8                EPWM8_BASE

/* TI C2000 特定結構體 */
typedef struct {
    uint32_t gpio_base;
    uint32_t pin_mask;
    uint16_t mux_value;     /* GPIO MUX配置 */
    uint16_t dir_value;     /* 方向配置 */
    uint16_t qual_value;    /* 限定配置 */
} ti_gpio_handle_t;

typedef struct {
    uint32_t sci_base;
    uint16_t tx_gpio;
    uint16_t rx_gpio;
    uint16_t tx_mux;
    uint16_t rx_mux;
} ti_uart_handle_t;

typedef struct {
    uint32_t spi_base;
    uint16_t clk_gpio;
    uint16_t mosi_gpio;
    uint16_t miso_gpio;
    uint16_t cs_gpio;
    uint16_t clk_mux;
    uint16_t mosi_mux;
    uint16_t miso_mux;
} ti_spi_handle_t;

typedef struct {
    uint32_t i2c_base;
    uint16_t sda_gpio;
    uint16_t scl_gpio;
    uint16_t sda_mux;
    uint16_t scl_mux;
} ti_i2c_handle_t;

typedef struct {
    uint32_t adc_base;
    uint16_t channel;
    uint16_t acqps;         /* 採樣保持時間 */
} ti_adc_handle_t;

typedef struct {
    uint32_t epwm_base;
    uint16_t pwm_a_gpio;
    uint16_t pwm_b_gpio;
    uint16_t pwm_a_mux;
    uint16_t pwm_b_mux;
    uint16_t period;        /* PWM週期 */
} ti_pwm_handle_t;

/* TI C2000 平台特定函數 */

/* 系統初始化 */
hal_status_t ti_system_init(void);
hal_status_t ti_system_clock_config(void);
void ti_system_get_clocks(hal_system_clocks_t *clocks);

/* GPIO 函數 */
hal_status_t ti_gpio_init(uint32_t gpio_port, const hal_gpio_config_t *config);
hal_status_t ti_gpio_write(uint32_t gpio_port, uint32_t pin, bool state);
bool ti_gpio_read(uint32_t gpio_port, uint32_t pin);
hal_status_t ti_gpio_toggle(uint32_t gpio_port, uint32_t pin);

/* UART 函數 */
hal_status_t ti_uart_init(uint32_t uart_instance, const hal_uart_config_t *config);
hal_status_t ti_uart_transmit(uint32_t uart_instance, const uint8_t *data, uint16_t size, uint32_t timeout);
hal_status_t ti_uart_receive(uint32_t uart_instance, uint8_t *data, uint16_t size, uint32_t timeout);

/* SPI 函數 */
hal_status_t ti_spi_init(uint32_t spi_instance, const hal_spi_config_t *config);
hal_status_t ti_spi_transmit(uint32_t spi_instance, const uint8_t *tx_data, uint16_t size, uint32_t timeout);
hal_status_t ti_spi_receive(uint32_t spi_instance, uint8_t *rx_data, uint16_t size, uint32_t timeout);
hal_status_t ti_spi_transmit_receive(uint32_t spi_instance, const uint8_t *tx_data, uint8_t *rx_data, uint16_t size, uint32_t timeout);

/* I2C 函數 */
hal_status_t ti_i2c_init(uint32_t i2c_instance, const hal_i2c_config_t *config);
hal_status_t ti_i2c_master_transmit(uint32_t i2c_instance, uint16_t dev_addr, const uint8_t *data, uint16_t size, uint32_t timeout);
hal_status_t ti_i2c_master_receive(uint32_t i2c_instance, uint16_t dev_addr, uint8_t *data, uint16_t size, uint32_t timeout);

/* ADC 函數 */
hal_status_t ti_adc_init(uint32_t adc_instance, const hal_adc_config_t *config);
hal_status_t ti_adc_start(uint32_t adc_instance);
hal_status_t ti_adc_stop(uint32_t adc_instance);
uint32_t ti_adc_read(uint32_t adc_instance, uint32_t channel);

/* PWM 函數 */
hal_status_t ti_pwm_init(uint32_t pwm_instance, const hal_pwm_config_t *config);
hal_status_t ti_pwm_start(uint32_t pwm_instance, uint32_t channel);
hal_status_t ti_pwm_stop(uint32_t pwm_instance, uint32_t channel);
hal_status_t ti_pwm_set_duty_cycle(uint32_t pwm_instance, uint32_t channel, uint32_t duty_cycle);

/* 延遲函數 */
void ti_delay_ms(uint32_t ms);
void ti_delay_us(uint32_t us);

/* 中斷控制 */
void ti_interrupt_enable(void);
void ti_interrupt_disable(void);

/* 工具函數 */
uint32_t ti_gpio_pin_to_number(uint32_t pin_mask);
uint32_t ti_get_system_clock_freq(void);

#ifdef __cplusplus
}
#endif

#endif /* TI_C2000_HAL_H */
