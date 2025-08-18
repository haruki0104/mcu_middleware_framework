/**
 * @file hal.c
 * @brief 硬體抽象層統一接口實現
 * @version 1.0
 * @date 2024
 */

#include "hal.h"
#include "platform_config.h"

/* 平台特定函數映射 */
#if (CURRENT_PLATFORM == PLATFORM_TI_C2000)
    #include "ti_c2000_hal.h"
    
    /* 系統函數映射 */
    #define platform_system_init            ti_system_init
    #define platform_system_clock_config   ti_system_clock_config
    #define platform_system_get_clocks     ti_system_get_clocks
    
    /* GPIO函數映射 */
    #define platform_gpio_init              ti_gpio_init
    #define platform_gpio_write             ti_gpio_write
    #define platform_gpio_read              ti_gpio_read
    #define platform_gpio_toggle            ti_gpio_toggle
    
    /* UART函數映射 */
    #define platform_uart_init              ti_uart_init
    #define platform_uart_transmit          ti_uart_transmit
    #define platform_uart_receive           ti_uart_receive
    
    /* SPI函數映射 */
    #define platform_spi_init               ti_spi_init
    #define platform_spi_transmit           ti_spi_transmit
    #define platform_spi_receive            ti_spi_receive
    #define platform_spi_transmit_receive   ti_spi_transmit_receive
    
    /* I2C函數映射 */
    #define platform_i2c_init               ti_i2c_init
    #define platform_i2c_master_transmit    ti_i2c_master_transmit
    #define platform_i2c_master_receive     ti_i2c_master_receive
    
    /* ADC函數映射 */
    #define platform_adc_init               ti_adc_init
    #define platform_adc_start              ti_adc_start
    #define platform_adc_stop               ti_adc_stop
    #define platform_adc_read               ti_adc_read
    
    /* PWM函數映射 */
    #define platform_pwm_init               ti_pwm_init
    #define platform_pwm_start              ti_pwm_start
    #define platform_pwm_stop               ti_pwm_stop
    #define platform_pwm_set_duty_cycle     ti_pwm_set_duty_cycle
    
    /* 延遲函數映射 */
    #define platform_delay_ms               ti_delay_ms
    #define platform_delay_us               ti_delay_us
    
    /* 中斷控制映射 */
    #define platform_interrupt_enable       ti_interrupt_enable
    #define platform_interrupt_disable      ti_interrupt_disable

#elif (CURRENT_PLATFORM == PLATFORM_STM32)
    #include "stm32_hal.h"
    
    /* 系統函數映射 */
    #define platform_system_init            stm32_system_init
    #define platform_system_clock_config   stm32_system_clock_config
    #define platform_system_get_clocks     stm32_system_get_clocks
    
    /* GPIO函數映射 */
    #define platform_gpio_init              stm32_gpio_init
    #define platform_gpio_write             stm32_gpio_write
    #define platform_gpio_read              stm32_gpio_read
    #define platform_gpio_toggle            stm32_gpio_toggle
    
    /* UART函數映射 */
    #define platform_uart_init              stm32_uart_init
    #define platform_uart_transmit          stm32_uart_transmit
    #define platform_uart_receive           stm32_uart_receive
    
    /* SPI函數映射 */
    #define platform_spi_init               stm32_spi_init
    #define platform_spi_transmit           stm32_spi_transmit
    #define platform_spi_receive            stm32_spi_receive
    #define platform_spi_transmit_receive   stm32_spi_transmit_receive
    
    /* I2C函數映射 */
    #define platform_i2c_init               stm32_i2c_init
    #define platform_i2c_master_transmit    stm32_i2c_master_transmit
    #define platform_i2c_master_receive     stm32_i2c_master_receive
    
    /* ADC函數映射 */
    #define platform_adc_init               stm32_adc_init
    #define platform_adc_start              stm32_adc_start
    #define platform_adc_stop               stm32_adc_stop
    #define platform_adc_read               stm32_adc_read
    
    /* PWM函數映射 */
    #define platform_pwm_init               stm32_pwm_init
    #define platform_pwm_start              stm32_pwm_start
    #define platform_pwm_stop               stm32_pwm_stop
    #define platform_pwm_set_duty_cycle     stm32_pwm_set_duty_cycle
    
    /* 延遲函數映射 */
    #define platform_delay_ms               stm32_delay_ms
    #define platform_delay_us               stm32_delay_us
    
    /* 中斷控制映射 */
    #define platform_interrupt_enable       stm32_interrupt_enable
    #define platform_interrupt_disable      stm32_interrupt_disable

#else
    #error "Unsupported platform"
#endif

/* 統一HAL接口實現 */

/* 系統初始化 */
hal_status_t hal_system_init(void)
{
    return platform_system_init();
}

hal_status_t hal_system_clock_config(void)
{
    return platform_system_clock_config();
}

void hal_system_get_clocks(hal_system_clocks_t *clocks)
{
    platform_system_get_clocks(clocks);
}

/* GPIO 接口 */
hal_status_t hal_gpio_init(uint32_t gpio_port, const hal_gpio_config_t *config)
{
    if (config == NULL) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_gpio_init(gpio_port, config);
}

hal_status_t hal_gpio_write(uint32_t gpio_port, uint32_t pin, bool state)
{
    return platform_gpio_write(gpio_port, pin, state);
}

bool hal_gpio_read(uint32_t gpio_port, uint32_t pin)
{
    return platform_gpio_read(gpio_port, pin);
}

hal_status_t hal_gpio_toggle(uint32_t gpio_port, uint32_t pin)
{
    return platform_gpio_toggle(gpio_port, pin);
}

/* UART 接口 */
#if HAL_UART_ENABLE
hal_status_t hal_uart_init(uint32_t uart_instance, const hal_uart_config_t *config)
{
    if (config == NULL || uart_instance >= HAL_UART_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_uart_init(uart_instance, config);
}

hal_status_t hal_uart_transmit(uint32_t uart_instance, const uint8_t *data, uint16_t size, uint32_t timeout)
{
    if (data == NULL || uart_instance >= HAL_UART_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_uart_transmit(uart_instance, data, size, timeout);
}

hal_status_t hal_uart_receive(uint32_t uart_instance, uint8_t *data, uint16_t size, uint32_t timeout)
{
    if (data == NULL || uart_instance >= HAL_UART_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_uart_receive(uart_instance, data, size, timeout);
}
#endif /* HAL_UART_ENABLE */

/* SPI 接口 */
#if HAL_SPI_ENABLE
hal_status_t hal_spi_init(uint32_t spi_instance, const hal_spi_config_t *config)
{
    if (config == NULL || spi_instance >= HAL_SPI_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_spi_init(spi_instance, config);
}

hal_status_t hal_spi_transmit(uint32_t spi_instance, const uint8_t *tx_data, uint16_t size, uint32_t timeout)
{
    if (tx_data == NULL || spi_instance >= HAL_SPI_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_spi_transmit(spi_instance, tx_data, size, timeout);
}

hal_status_t hal_spi_receive(uint32_t spi_instance, uint8_t *rx_data, uint16_t size, uint32_t timeout)
{
    if (rx_data == NULL || spi_instance >= HAL_SPI_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_spi_receive(spi_instance, rx_data, size, timeout);
}

hal_status_t hal_spi_transmit_receive(uint32_t spi_instance, const uint8_t *tx_data, uint8_t *rx_data, uint16_t size, uint32_t timeout)
{
    if (tx_data == NULL || rx_data == NULL || spi_instance >= HAL_SPI_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_spi_transmit_receive(spi_instance, tx_data, rx_data, size, timeout);
}
#endif /* HAL_SPI_ENABLE */

/* I2C 接口 */
#if HAL_I2C_ENABLE
hal_status_t hal_i2c_init(uint32_t i2c_instance, const hal_i2c_config_t *config)
{
    if (config == NULL || i2c_instance >= HAL_I2C_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_i2c_init(i2c_instance, config);
}

hal_status_t hal_i2c_master_transmit(uint32_t i2c_instance, uint16_t dev_addr, const uint8_t *data, uint16_t size, uint32_t timeout)
{
    if (data == NULL || i2c_instance >= HAL_I2C_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_i2c_master_transmit(i2c_instance, dev_addr, data, size, timeout);
}

hal_status_t hal_i2c_master_receive(uint32_t i2c_instance, uint16_t dev_addr, uint8_t *data, uint16_t size, uint32_t timeout)
{
    if (data == NULL || i2c_instance >= HAL_I2C_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_i2c_master_receive(i2c_instance, dev_addr, data, size, timeout);
}
#endif /* HAL_I2C_ENABLE */

/* ADC 接口 */
#if HAL_ADC_ENABLE
hal_status_t hal_adc_init(uint32_t adc_instance, const hal_adc_config_t *config)
{
    if (config == NULL || adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_adc_init(adc_instance, config);
}

hal_status_t hal_adc_start(uint32_t adc_instance)
{
    if (adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_adc_start(adc_instance);
}

hal_status_t hal_adc_stop(uint32_t adc_instance)
{
    if (adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_adc_stop(adc_instance);
}

uint32_t hal_adc_read(uint32_t adc_instance, uint32_t channel)
{
    if (adc_instance >= HAL_ADC_MAX_INSTANCES || channel >= HAL_ADC_MAX_CHANNELS) {
        return 0;
    }
    
    return platform_adc_read(adc_instance, channel);
}
#endif /* HAL_ADC_ENABLE */

/* PWM 接口 */
#if HAL_PWM_ENABLE
hal_status_t hal_pwm_init(uint32_t pwm_instance, const hal_pwm_config_t *config)
{
    if (config == NULL || pwm_instance >= HAL_PWM_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_pwm_init(pwm_instance, config);
}

hal_status_t hal_pwm_start(uint32_t pwm_instance, uint32_t channel)
{
    if (pwm_instance >= HAL_PWM_MAX_INSTANCES || channel >= HAL_PWM_MAX_CHANNELS) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_pwm_start(pwm_instance, channel);
}

hal_status_t hal_pwm_stop(uint32_t pwm_instance, uint32_t channel)
{
    if (pwm_instance >= HAL_PWM_MAX_INSTANCES || channel >= HAL_PWM_MAX_CHANNELS) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_pwm_stop(pwm_instance, channel);
}

hal_status_t hal_pwm_set_duty_cycle(uint32_t pwm_instance, uint32_t channel, uint32_t duty_cycle)
{
    if (pwm_instance >= HAL_PWM_MAX_INSTANCES || 
        channel >= HAL_PWM_MAX_CHANNELS || 
        duty_cycle > 100) {
        return HAL_INVALID_PARAM;
    }
    
    return platform_pwm_set_duty_cycle(pwm_instance, channel, duty_cycle);
}
#endif /* HAL_PWM_ENABLE */

/* 延遲函數 */
void hal_delay_ms(uint32_t ms)
{
    platform_delay_ms(ms);
}

void hal_delay_us(uint32_t us)
{
    platform_delay_us(us);
}

/* 中斷控制 */
void hal_interrupt_enable(void)
{
    platform_interrupt_enable();
}

void hal_interrupt_disable(void)
{
    platform_interrupt_disable();
}
