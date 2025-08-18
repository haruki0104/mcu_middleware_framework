/**
 * @file ti_c2000_hal.c
 * @brief TI C2000系列MCU硬體抽象層實現
 * @version 1.0
 * @date 2024
 */

#include "ti_c2000_hal.h"
#include "platform_config.h"

#ifdef __TMS320C28XX__

/* 靜態變量 */
static ti_gpio_handle_t gpio_handles[HAL_GPIO_MAX_PINS];
static ti_uart_handle_t uart_handles[HAL_UART_MAX_INSTANCES];
static ti_spi_handle_t spi_handles[HAL_SPI_MAX_INSTANCES];
static ti_i2c_handle_t i2c_handles[HAL_I2C_MAX_INSTANCES];
static ti_adc_handle_t adc_handles[HAL_ADC_MAX_INSTANCES];
static ti_pwm_handle_t pwm_handles[HAL_PWM_MAX_INSTANCES];

/* 系統初始化 */
hal_status_t ti_system_init(void)
{
    /* 初始化設備 */
    Device_init();
    
    /* 禁用看門狗 */
    Device_initGPIO();
    
    /* 初始化PIE控制 */
    Interrupt_initModule();
    Interrupt_initVectorTable();
    
    return HAL_OK;
}

hal_status_t ti_system_clock_config(void)
{
    /* 配置系統時鐘 - 通常在Device_init()中已完成 */
    /* 這裡可以添加額外的時鐘配置 */
    
    return HAL_OK;
}

void ti_system_get_clocks(hal_system_clocks_t *clocks)
{
    if (clocks == NULL) return;
    
    clocks->sysclk_freq = Device_SYSCLK_FREQ;
    clocks->hclk_freq = Device_SYSCLK_FREQ;    /* C2000沒有AHB概念 */
    clocks->pclk_freq = Device_LSPCLK_FREQ;    /* 低速外設時鐘 */
}

/* GPIO 函數實現 */
hal_status_t ti_gpio_init(uint32_t gpio_port, const hal_gpio_config_t *config)
{
    if (config == NULL) return HAL_INVALID_PARAM;
    
    uint32_t gpio_pin = gpio_port + config->pin;
    
    /* 配置GPIO MUX */
    GPIO_setPinConfig(gpio_pin);
    
    /* 配置方向 */
    if (config->mode == HAL_GPIO_MODE_OUTPUT) {
        GPIO_setDirectionMode(gpio_pin, GPIO_DIR_MODE_OUT);
    } else {
        GPIO_setDirectionMode(gpio_pin, GPIO_DIR_MODE_IN);
    }
    
    /* 配置上下拉 */
    switch (config->pull) {
        case HAL_GPIO_PULL_UP:
            GPIO_setPadConfig(gpio_pin, GPIO_PIN_TYPE_PULLUP);
            break;
        case HAL_GPIO_PULL_DOWN:
            /* C2000沒有內建下拉，使用標準配置 */
            GPIO_setPadConfig(gpio_pin, GPIO_PIN_TYPE_STD);
            break;
        case HAL_GPIO_PULL_NONE:
        default:
            GPIO_setPadConfig(gpio_pin, GPIO_PIN_TYPE_STD);
            break;
    }
    
    /* 配置限定器 */
    GPIO_setQualificationMode(gpio_pin, GPIO_QUAL_SYNC);
    
    return HAL_OK;
}

hal_status_t ti_gpio_write(uint32_t gpio_port, uint32_t pin, bool state)
{
    uint32_t gpio_pin = gpio_port + pin;
    
    if (state) {
        GPIO_writePin(gpio_pin, 1);
    } else {
        GPIO_writePin(gpio_pin, 0);
    }
    
    return HAL_OK;
}

bool ti_gpio_read(uint32_t gpio_port, uint32_t pin)
{
    uint32_t gpio_pin = gpio_port + pin;
    return (GPIO_readPin(gpio_pin) == 1);
}

hal_status_t ti_gpio_toggle(uint32_t gpio_port, uint32_t pin)
{
    uint32_t gpio_pin = gpio_port + pin;
    GPIO_togglePin(gpio_pin);
    return HAL_OK;
}

/* UART 函數實現 */
hal_status_t ti_uart_init(uint32_t uart_instance, const hal_uart_config_t *config)
{
    if (config == NULL || uart_instance >= HAL_UART_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t sci_base;
    switch (uart_instance) {
        case 0: sci_base = SCIA_BASE; break;
        case 1: sci_base = SCIB_BASE; break;
        case 2: sci_base = SCIC_BASE; break;
        default: return HAL_INVALID_PARAM;
    }
    
    uart_handles[uart_instance].sci_base = sci_base;
    
    /* 配置SCI */
    SCI_disableModule(sci_base);
    
    /* 設置波特率 */
    SCI_setBaud(sci_base, Device_LSPCLK_FREQ, config->baudrate);
    
    /* 配置數據格式 */
    SCI_setConfig(sci_base, Device_LSPCLK_FREQ, config->baudrate,
                  (SCI_CONFIG_WLEN_8 | SCI_CONFIG_STOP_ONE | SCI_CONFIG_PAR_NONE));
    
    /* 啟用FIFO */
    SCI_enableFIFO(sci_base);
    SCI_enableModule(sci_base);
    SCI_performSoftwareReset(sci_base);
    
    return HAL_OK;
}

hal_status_t ti_uart_transmit(uint32_t uart_instance, const uint8_t *data, uint16_t size, uint32_t timeout)
{
    if (data == NULL || uart_instance >= HAL_UART_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t sci_base = uart_handles[uart_instance].sci_base;
    
    for (uint16_t i = 0; i < size; i++) {
        /* 等待發送緩衝區準備好 */
        while (!SCI_isTransmitterBusy(sci_base)) {
            /* 可以添加超時檢查 */
        }
        SCI_writeCharBlockingFIFO(sci_base, data[i]);
    }
    
    return HAL_OK;
}

hal_status_t ti_uart_receive(uint32_t uart_instance, uint8_t *data, uint16_t size, uint32_t timeout)
{
    if (data == NULL || uart_instance >= HAL_UART_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t sci_base = uart_handles[uart_instance].sci_base;
    
    for (uint16_t i = 0; i < size; i++) {
        /* 等待接收數據 */
        while (!SCI_isDataAvailableNonFIFO(sci_base)) {
            /* 可以添加超時檢查 */
        }
        data[i] = SCI_readCharBlockingFIFO(sci_base);
    }
    
    return HAL_OK;
}

/* ADC 函數實現 */
hal_status_t ti_adc_init(uint32_t adc_instance, const hal_adc_config_t *config)
{
    if (config == NULL || adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t adc_base;
    switch (adc_instance) {
        case 0: adc_base = ADCA_BASE; break;
        case 1: adc_base = ADCB_BASE; break;
        default: return HAL_INVALID_PARAM;
    }
    
    adc_handles[adc_instance].adc_base = adc_base;
    
    /* 配置ADC */
    ADC_setPrescaler(adc_base, ADC_CLK_DIV_4_0);
    ADC_setMode(adc_base, config->resolution, ADC_MODE_SINGLE_ENDED);
    ADC_setInterruptPulseMode(adc_base, ADC_PULSE_END_OF_CONV);
    ADC_enableConverter(adc_base);
    
    /* 等待ADC準備就緒 */
    DEVICE_DELAY_US(1000);
    
    return HAL_OK;
}

hal_status_t ti_adc_start(uint32_t adc_instance)
{
    if (adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t adc_base = adc_handles[adc_instance].adc_base;
    ADC_enableConverter(adc_base);
    
    return HAL_OK;
}

hal_status_t ti_adc_stop(uint32_t adc_instance)
{
    if (adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t adc_base = adc_handles[adc_instance].adc_base;
    ADC_disableConverter(adc_base);
    
    return HAL_OK;
}

uint32_t ti_adc_read(uint32_t adc_instance, uint32_t channel)
{
    if (adc_instance >= HAL_ADC_MAX_INSTANCES || channel >= HAL_ADC_MAX_CHANNELS) {
        return 0;
    }
    
    uint32_t adc_base = adc_handles[adc_instance].adc_base;
    
    /* 配置SOC (Start of Conversion) */
    ADC_setupSOC(adc_base, ADC_SOC_NUMBER0, ADC_TRIGGER_SW_ONLY, 
                 (ADC_Channel)channel, 15); /* 15 SYSCLK cycles acquisition window */
    
    /* 啟動轉換 */
    ADC_forceSOC(adc_base, ADC_SOC_NUMBER0);
    
    /* 等待轉換完成 */
    while (!ADC_getInterruptStatus(adc_base, ADC_INT_NUMBER1)) {
        /* 等待轉換完成 */
    }
    
    /* 清除中斷標誌 */
    ADC_clearInterruptStatus(adc_base, ADC_INT_NUMBER1);
    
    /* 讀取結果 */
    return ADC_readResult(adc_base, ADC_SOC_NUMBER0);
}

/* PWM 函數實現 */
hal_status_t ti_pwm_init(uint32_t pwm_instance, const hal_pwm_config_t *config)
{
    if (config == NULL || pwm_instance >= HAL_PWM_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t epwm_base = EPWM1_BASE + (pwm_instance * 0x100);
    pwm_handles[pwm_instance].epwm_base = epwm_base;
    
    /* 計算週期值 */
    uint16_t period = (uint16_t)(Device_SYSCLK_FREQ / config->frequency / 2);
    pwm_handles[pwm_instance].period = period;
    
    /* 配置ePWM */
    EPWM_setTimeBasePeriod(epwm_base, period);
    EPWM_setPhaseShift(epwm_base, 0U);
    EPWM_setTimeBaseCounter(epwm_base, 0U);
    
    /* 配置計數模式 */
    EPWM_setTimeBaseCounterMode(epwm_base, EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_setClockPrescaler(epwm_base, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);
    
    /* 配置動作限定器 */
    EPWM_setActionQualifierAction(epwm_base, EPWM_AQ_OUTPUT_A, 
                                  EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(epwm_base, EPWM_AQ_OUTPUT_A, 
                                  EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);
    
    /* 設置初始佔空比 */
    uint16_t compare_value = (uint16_t)((uint32_t)period * config->duty_cycle / 100);
    EPWM_setCounterCompareValue(epwm_base, EPWM_COUNTER_COMPARE_A, compare_value);
    
    return HAL_OK;
}

hal_status_t ti_pwm_start(uint32_t pwm_instance, uint32_t channel)
{
    if (pwm_instance >= HAL_PWM_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t epwm_base = pwm_handles[pwm_instance].epwm_base;
    
    /* 啟動時間基準 */
    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
    
    return HAL_OK;
}

hal_status_t ti_pwm_stop(uint32_t pwm_instance, uint32_t channel)
{
    if (pwm_instance >= HAL_PWM_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t epwm_base = pwm_handles[pwm_instance].epwm_base;
    
    /* 停止PWM輸出 */
    EPWM_setActionQualifierAction(epwm_base, EPWM_AQ_OUTPUT_A, 
                                  EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
    
    return HAL_OK;
}

hal_status_t ti_pwm_set_duty_cycle(uint32_t pwm_instance, uint32_t channel, uint32_t duty_cycle)
{
    if (pwm_instance >= HAL_PWM_MAX_INSTANCES || duty_cycle > 100) {
        return HAL_INVALID_PARAM;
    }
    
    uint32_t epwm_base = pwm_handles[pwm_instance].epwm_base;
    uint16_t period = pwm_handles[pwm_instance].period;
    
    uint16_t compare_value = (uint16_t)((uint32_t)period * duty_cycle / 100);
    EPWM_setCounterCompareValue(epwm_base, EPWM_COUNTER_COMPARE_A, compare_value);
    
    return HAL_OK;
}

/* 延遲函數 */
void ti_delay_ms(uint32_t ms)
{
    DEVICE_DELAY_US(ms * 1000);
}

void ti_delay_us(uint32_t us)
{
    DEVICE_DELAY_US(us);
}

/* 中斷控制 */
void ti_interrupt_enable(void)
{
    EINT;   /* Enable Global interrupt INTM */
    ERTM;   /* Enable Global realtime interrupt DBGM */
}

void ti_interrupt_disable(void)
{
    DINT;   /* Disable Global interrupt INTM */
    DRTM;   /* Disable Global realtime interrupt DBGM */
}

/* 工具函數 */
uint32_t ti_gpio_pin_to_number(uint32_t pin_mask)
{
    uint32_t pin_number = 0;
    while (pin_mask > 1) {
        pin_mask >>= 1;
        pin_number++;
    }
    return pin_number;
}

uint32_t ti_get_system_clock_freq(void)
{
    return Device_SYSCLK_FREQ;
}

#endif /* __TMS320C28XX__ */
