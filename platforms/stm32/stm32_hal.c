/**
 * @file stm32_hal.c
 * @brief STM32系列MCU硬體抽象層實現
 * @version 1.0
 * @date 2024
 */

#include "stm32_hal.h"
#include "platform_config.h"

#ifdef STM32G474xx

/* 靜態變量 */
static stm32_gpio_handle_t gpio_handles[HAL_GPIO_MAX_PINS];
static stm32_uart_handle_t uart_handles[HAL_UART_MAX_INSTANCES];
static stm32_spi_handle_t spi_handles[HAL_SPI_MAX_INSTANCES];
static stm32_i2c_handle_t i2c_handles[HAL_I2C_MAX_INSTANCES];
static stm32_adc_handle_t adc_handles[HAL_ADC_MAX_INSTANCES];
static stm32_pwm_handle_t pwm_handles[HAL_PWM_MAX_INSTANCES];

/* 系統初始化 */
hal_status_t stm32_system_init(void)
{
    /* 重置所有外設 */
    HAL_Init();
    
    /* 配置系統時鐘 */
    if (stm32_system_clock_config() != HAL_OK) {
        return HAL_ERROR;
    }
    
    return HAL_OK;
}

hal_status_t stm32_system_clock_config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    
    /* 配置主內部RC振盪器 */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
    RCC_OscInitStruct.PLL.PLLN = 85;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
    
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        return HAL_ERROR;
    }
    
    /* 配置CPU、AHB和APB時鐘 */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) {
        return HAL_ERROR;
    }
    
    return HAL_OK;
}

void stm32_system_get_clocks(hal_system_clocks_t *clocks)
{
    if (clocks == NULL) return;
    
    clocks->sysclk_freq = HAL_RCC_GetSysClockFreq();
    clocks->hclk_freq = HAL_RCC_GetHCLKFreq();
    clocks->pclk_freq = HAL_RCC_GetPCLK1Freq();
}

/* GPIO 函數實現 */
hal_status_t stm32_gpio_init(uint32_t gpio_port, const hal_gpio_config_t *config)
{
    if (config == NULL) return HAL_INVALID_PARAM;
    
    GPIO_TypeDef *port = stm32_get_gpio_port(gpio_port);
    if (port == NULL) return HAL_INVALID_PARAM;
    
    /* 啟用GPIO時鐘 */
    switch (gpio_port) {
        case STM32_GPIO_PORT_A: __HAL_RCC_GPIOA_CLK_ENABLE(); break;
        case STM32_GPIO_PORT_B: __HAL_RCC_GPIOB_CLK_ENABLE(); break;
        case STM32_GPIO_PORT_C: __HAL_RCC_GPIOC_CLK_ENABLE(); break;
        case STM32_GPIO_PORT_D: __HAL_RCC_GPIOD_CLK_ENABLE(); break;
        case STM32_GPIO_PORT_E: __HAL_RCC_GPIOE_CLK_ENABLE(); break;
        case STM32_GPIO_PORT_F: __HAL_RCC_GPIOF_CLK_ENABLE(); break;
        case STM32_GPIO_PORT_G: __HAL_RCC_GPIOG_CLK_ENABLE(); break;
        default: return HAL_INVALID_PARAM;
    }
    
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = stm32_get_gpio_pin(config->pin);
    
    /* 配置模式 */
    switch (config->mode) {
        case HAL_GPIO_MODE_INPUT:
            GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
            break;
        case HAL_GPIO_MODE_OUTPUT:
            GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
            break;
        case HAL_GPIO_MODE_AF:
            GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
            break;
        case HAL_GPIO_MODE_ANALOG:
            GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
            break;
        default:
            return HAL_INVALID_PARAM;
    }
    
    /* 配置上下拉 */
    switch (config->pull) {
        case HAL_GPIO_PULL_NONE:
            GPIO_InitStruct.Pull = GPIO_NOPULL;
            break;
        case HAL_GPIO_PULL_UP:
            GPIO_InitStruct.Pull = GPIO_PULLUP;
            break;
        case HAL_GPIO_PULL_DOWN:
            GPIO_InitStruct.Pull = GPIO_PULLDOWN;
            break;
        default:
            return HAL_INVALID_PARAM;
    }
    
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    
    HAL_GPIO_Init(port, &GPIO_InitStruct);
    
    return HAL_OK;
}

hal_status_t stm32_gpio_write(uint32_t gpio_port, uint32_t pin, bool state)
{
    GPIO_TypeDef *port = stm32_get_gpio_port(gpio_port);
    if (port == NULL) return HAL_INVALID_PARAM;
    
    uint16_t gpio_pin = stm32_get_gpio_pin(pin);
    HAL_GPIO_WritePin(port, gpio_pin, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
    
    return HAL_OK;
}

bool stm32_gpio_read(uint32_t gpio_port, uint32_t pin)
{
    GPIO_TypeDef *port = stm32_get_gpio_port(gpio_port);
    if (port == NULL) return false;
    
    uint16_t gpio_pin = stm32_get_gpio_pin(pin);
    return (HAL_GPIO_ReadPin(port, gpio_pin) == GPIO_PIN_SET);
}

hal_status_t stm32_gpio_toggle(uint32_t gpio_port, uint32_t pin)
{
    GPIO_TypeDef *port = stm32_get_gpio_port(gpio_port);
    if (port == NULL) return HAL_INVALID_PARAM;
    
    uint16_t gpio_pin = stm32_get_gpio_pin(pin);
    HAL_GPIO_TogglePin(port, gpio_pin);
    
    return HAL_OK;
}

/* UART 函數實現 */
hal_status_t stm32_uart_init(uint32_t uart_instance, const hal_uart_config_t *config)
{
    if (config == NULL || uart_instance >= HAL_UART_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    UART_HandleTypeDef *huart = &uart_handles[uart_instance].handle;
    
    /* 配置UART實例 */
    switch (uart_instance) {
        case STM32_UART_1:
            huart->Instance = USART1;
            __HAL_RCC_USART1_CLK_ENABLE();
            break;
        case STM32_UART_2:
            huart->Instance = USART2;
            __HAL_RCC_USART2_CLK_ENABLE();
            break;
        case STM32_UART_3:
            huart->Instance = USART3;
            __HAL_RCC_USART3_CLK_ENABLE();
            break;
        default:
            return HAL_INVALID_PARAM;
    }
    
    /* 配置UART參數 */
    huart->Init.BaudRate = config->baudrate;
    huart->Init.WordLength = UART_WORDLENGTH_8B;
    huart->Init.StopBits = UART_STOPBITS_1;
    huart->Init.Parity = UART_PARITY_NONE;
    huart->Init.Mode = UART_MODE_TX_RX;
    huart->Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart->Init.OverSampling = UART_OVERSAMPLING_16;
    
    if (HAL_UART_Init(huart) != HAL_OK) {
        return HAL_ERROR;
    }
    
    return HAL_OK;
}

hal_status_t stm32_uart_transmit(uint32_t uart_instance, const uint8_t *data, uint16_t size, uint32_t timeout)
{
    if (data == NULL || uart_instance >= HAL_UART_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    UART_HandleTypeDef *huart = &uart_handles[uart_instance].handle;
    HAL_StatusTypeDef status = HAL_UART_Transmit(huart, (uint8_t*)data, size, timeout);
    
    return stm32_hal_status_convert(status);
}

hal_status_t stm32_uart_receive(uint32_t uart_instance, uint8_t *data, uint16_t size, uint32_t timeout)
{
    if (data == NULL || uart_instance >= HAL_UART_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    UART_HandleTypeDef *huart = &uart_handles[uart_instance].handle;
    HAL_StatusTypeDef status = HAL_UART_Receive(huart, data, size, timeout);
    
    return stm32_hal_status_convert(status);
}

/* ADC 函數實現 */
hal_status_t stm32_adc_init(uint32_t adc_instance, const hal_adc_config_t *config)
{
    if (config == NULL || adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    ADC_HandleTypeDef *hadc = &adc_handles[adc_instance].handle;
    
    /* 配置ADC實例 */
    switch (adc_instance) {
        case STM32_ADC_1:
            hadc->Instance = ADC1;
            __HAL_RCC_ADC12_CLK_ENABLE();
            break;
        case STM32_ADC_2:
            hadc->Instance = ADC2;
            __HAL_RCC_ADC12_CLK_ENABLE();
            break;
        default:
            return HAL_INVALID_PARAM;
    }
    
    /* 配置ADC參數 */
    hadc->Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc->Init.Resolution = ADC_RESOLUTION_12B;
    hadc->Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc->Init.GainCompensation = 0;
    hadc->Init.ScanConvMode = ADC_SCAN_DISABLE;
    hadc->Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadc->Init.LowPowerAutoWait = DISABLE;
    hadc->Init.ContinuousConvMode = DISABLE;
    hadc->Init.NbrOfConversion = 1;
    hadc->Init.DiscontinuousConvMode = DISABLE;
    hadc->Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc->Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc->Init.DMAContinuousRequests = DISABLE;
    hadc->Init.Overrun = ADC_OVR_DATA_PRESERVED;
    hadc->Init.OversamplingMode = DISABLE;
    
    if (HAL_ADC_Init(hadc) != HAL_OK) {
        return HAL_ERROR;
    }
    
    /* 校準ADC */
    if (HAL_ADCEx_Calibration_Start(hadc, ADC_SINGLE_ENDED) != HAL_OK) {
        return HAL_ERROR;
    }
    
    return HAL_OK;
}

hal_status_t stm32_adc_start(uint32_t adc_instance)
{
    if (adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    ADC_HandleTypeDef *hadc = &adc_handles[adc_instance].handle;
    HAL_StatusTypeDef status = HAL_ADC_Start(hadc);
    
    return stm32_hal_status_convert(status);
}

hal_status_t stm32_adc_stop(uint32_t adc_instance)
{
    if (adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    ADC_HandleTypeDef *hadc = &adc_handles[adc_instance].handle;
    HAL_StatusTypeDef status = HAL_ADC_Stop(hadc);
    
    return stm32_hal_status_convert(status);
}

uint32_t stm32_adc_read(uint32_t adc_instance, uint32_t channel)
{
    if (adc_instance >= HAL_ADC_MAX_INSTANCES) {
        return 0;
    }
    
    ADC_HandleTypeDef *hadc = &adc_handles[adc_instance].handle;
    ADC_ChannelConfTypeDef sConfig = {0};
    
    /* 配置ADC通道 */
    sConfig.Channel = channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_247CYCLES_5;
    sConfig.SingleDiff = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset = 0;
    
    if (HAL_ADC_ConfigChannel(hadc, &sConfig) != HAL_OK) {
        return 0;
    }
    
    /* 啟動轉換 */
    if (HAL_ADC_Start(hadc) != HAL_OK) {
        return 0;
    }
    
    /* 等待轉換完成 */
    if (HAL_ADC_PollForConversion(hadc, 100) != HAL_OK) {
        return 0;
    }
    
    /* 讀取結果 */
    uint32_t value = HAL_ADC_GetValue(hadc);
    
    /* 停止ADC */
    HAL_ADC_Stop(hadc);
    
    return value;
}

/* PWM 函數實現 */
hal_status_t stm32_pwm_init(uint32_t pwm_instance, const hal_pwm_config_t *config)
{
    if (config == NULL || pwm_instance >= HAL_PWM_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    TIM_HandleTypeDef *htim = &pwm_handles[pwm_instance].handle;
    
    /* 配置Timer實例 */
    switch (pwm_instance) {
        case STM32_TIM_1:
            htim->Instance = TIM1;
            __HAL_RCC_TIM1_CLK_ENABLE();
            break;
        case STM32_TIM_2:
            htim->Instance = TIM2;
            __HAL_RCC_TIM2_CLK_ENABLE();
            break;
        case STM32_TIM_3:
            htim->Instance = TIM3;
            __HAL_RCC_TIM3_CLK_ENABLE();
            break;
        default:
            return HAL_INVALID_PARAM;
    }
    
    /* 計算預分頻和週期 */
    uint32_t timer_clock = HAL_RCC_GetPCLK1Freq() * 2;  /* APB1 timer clock */
    uint32_t prescaler = (timer_clock / 1000000) - 1;   /* 1MHz timer clock */
    uint32_t period = (1000000 / config->frequency) - 1;
    
    /* 配置Timer */
    htim->Init.Prescaler = prescaler;
    htim->Init.CounterMode = TIM_COUNTERMODE_UP;
    htim->Init.Period = period;
    htim->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    
    if (HAL_TIM_PWM_Init(htim) != HAL_OK) {
        return HAL_ERROR;
    }
    
    /* 配置PWM通道 */
    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = (period * config->duty_cycle) / 100;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    
    if (HAL_TIM_PWM_ConfigChannel(htim, &sConfigOC, TIM_CHANNEL_1) != HAL_OK) {
        return HAL_ERROR;
    }
    
    return HAL_OK;
}

hal_status_t stm32_pwm_start(uint32_t pwm_instance, uint32_t channel)
{
    if (pwm_instance >= HAL_PWM_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    TIM_HandleTypeDef *htim = &pwm_handles[pwm_instance].handle;
    uint32_t tim_channel = (channel == 0) ? TIM_CHANNEL_1 : 
                          (channel == 1) ? TIM_CHANNEL_2 :
                          (channel == 2) ? TIM_CHANNEL_3 : TIM_CHANNEL_4;
    
    HAL_StatusTypeDef status = HAL_TIM_PWM_Start(htim, tim_channel);
    return stm32_hal_status_convert(status);
}

hal_status_t stm32_pwm_stop(uint32_t pwm_instance, uint32_t channel)
{
    if (pwm_instance >= HAL_PWM_MAX_INSTANCES) {
        return HAL_INVALID_PARAM;
    }
    
    TIM_HandleTypeDef *htim = &pwm_handles[pwm_instance].handle;
    uint32_t tim_channel = (channel == 0) ? TIM_CHANNEL_1 : 
                          (channel == 1) ? TIM_CHANNEL_2 :
                          (channel == 2) ? TIM_CHANNEL_3 : TIM_CHANNEL_4;
    
    HAL_StatusTypeDef status = HAL_TIM_PWM_Stop(htim, tim_channel);
    return stm32_hal_status_convert(status);
}

hal_status_t stm32_pwm_set_duty_cycle(uint32_t pwm_instance, uint32_t channel, uint32_t duty_cycle)
{
    if (pwm_instance >= HAL_PWM_MAX_INSTANCES || duty_cycle > 100) {
        return HAL_INVALID_PARAM;
    }
    
    TIM_HandleTypeDef *htim = &pwm_handles[pwm_instance].handle;
    uint32_t tim_channel = (channel == 0) ? TIM_CHANNEL_1 : 
                          (channel == 1) ? TIM_CHANNEL_2 :
                          (channel == 2) ? TIM_CHANNEL_3 : TIM_CHANNEL_4;
    
    uint32_t pulse = (htim->Init.Period * duty_cycle) / 100;
    __HAL_TIM_SET_COMPARE(htim, tim_channel, pulse);
    
    return HAL_OK;
}

/* 延遲函數 */
void stm32_delay_ms(uint32_t ms)
{
    HAL_Delay(ms);
}

void stm32_delay_us(uint32_t us)
{
    /* STM32沒有內建微秒延遲，使用簡單循環 */
    uint32_t cycles = (HAL_RCC_GetHCLKFreq() / 1000000) * us;
    for (volatile uint32_t i = 0; i < cycles; i++) {
        __NOP();
    }
}

/* 中斷控制 */
void stm32_interrupt_enable(void)
{
    __enable_irq();
}

void stm32_interrupt_disable(void)
{
    __disable_irq();
}

/* 工具函數 */
GPIO_TypeDef* stm32_get_gpio_port(uint32_t port_num)
{
    switch (port_num) {
        case STM32_GPIO_PORT_A: return GPIOA;
        case STM32_GPIO_PORT_B: return GPIOB;
        case STM32_GPIO_PORT_C: return GPIOC;
        case STM32_GPIO_PORT_D: return GPIOD;
        case STM32_GPIO_PORT_E: return GPIOE;
        case STM32_GPIO_PORT_F: return GPIOF;
        case STM32_GPIO_PORT_G: return GPIOG;
        default: return NULL;
    }
}

uint32_t stm32_get_gpio_pin(uint32_t pin_num)
{
    return (1 << pin_num);
}

hal_status_t stm32_hal_status_convert(HAL_StatusTypeDef stm32_status)
{
    switch (stm32_status) {
        case HAL_OK: return HAL_OK;
        case HAL_ERROR: return HAL_ERROR;
        case HAL_BUSY: return HAL_BUSY;
        case HAL_TIMEOUT: return HAL_TIMEOUT;
        default: return HAL_ERROR;
    }
}

#endif /* STM32G474xx */
