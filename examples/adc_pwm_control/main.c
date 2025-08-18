/**
 * @file main.c
 * @brief ADC和PWM控制範例
 * @description 展示如何使用ADC讀取類比信號並控制PWM輸出
 * @version 1.0
 * @date 2024
 */

#include "hal.h"
#include "platform_config.h"

/* ADC配置 */
#define ADC_INSTANCE    0
#define ADC_CHANNEL     0
#define ADC_RESOLUTION  12  /* 12位ADC */

/* PWM配置 */
#define PWM_INSTANCE    0
#define PWM_CHANNEL     0
#define PWM_FREQUENCY   1000  /* 1kHz */

/* UART配置 (用於調試輸出) */
#define UART_INSTANCE   0
#define UART_BAUDRATE   115200

/* 採樣和更新間隔 */
#define SAMPLE_INTERVAL_MS  100

/* 全局變量 */
static uint32_t adc_value = 0;
static uint32_t pwm_duty = 0;

/**
 * @brief UART發送字符串 (簡化版)
 * @param str 要發送的字符串
 */
void debug_print(const char* str)
{
    uint16_t len = 0;
    while (str[len] != '\0') len++;  /* 計算字符串長度 */
    hal_uart_transmit(UART_INSTANCE, (const uint8_t*)str, len, 1000);
}

/**
 * @brief 簡化的整數轉字符串函數
 * @param value 整數值
 * @param buffer 輸出緩衝區
 * @param base 進制 (10或16)
 */
void int_to_string(uint32_t value, char* buffer, int base)
{
    char temp[16];
    int i = 0, j = 0;
    
    if (value == 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return;
    }
    
    /* 轉換為字符 */
    while (value > 0) {
        int digit = value % base;
        if (digit < 10) {
            temp[i] = '0' + digit;
        } else {
            temp[i] = 'A' + (digit - 10);
        }
        value /= base;
        i++;
    }
    
    /* 反轉字符串 */
    while (i > 0) {
        buffer[j++] = temp[--i];
    }
    buffer[j] = '\0';
}

/**
 * @brief 初始化所有外設
 * @return hal_status_t 初始化狀態
 */
hal_status_t init_peripherals(void)
{
    hal_status_t status;
    
    /* 系統初始化 */
    status = hal_system_init();
    if (status != HAL_OK) return status;
    
    status = hal_system_clock_config();
    if (status != HAL_OK) return status;
    
    /* 初始化UART (用於調試) */
    hal_uart_config_t uart_config = {
        .baudrate = UART_BAUDRATE,
        .databits = 8,
        .stopbits = 1,
        .parity = 0
    };
    
    status = hal_uart_init(UART_INSTANCE, &uart_config);
    if (status != HAL_OK) return status;
    
    /* 初始化ADC */
    hal_adc_config_t adc_config = {
        .resolution = ADC_RESOLUTION,
        .sampling_time = 15  /* 採樣時間 */
    };
    
    status = hal_adc_init(ADC_INSTANCE, &adc_config);
    if (status != HAL_OK) return status;
    
    /* 啟動ADC */
    status = hal_adc_start(ADC_INSTANCE);
    if (status != HAL_OK) return status;
    
    /* 初始化PWM */
    hal_pwm_config_t pwm_config = {
        .frequency = PWM_FREQUENCY,
        .duty_cycle = 0,  /* 初始佔空比為0% */
        .polarity = true  /* 正極性 */
    };
    
    status = hal_pwm_init(PWM_INSTANCE, &pwm_config);
    if (status != HAL_OK) return status;
    
    /* 啟動PWM */
    status = hal_pwm_start(PWM_INSTANCE, PWM_CHANNEL);
    if (status != HAL_OK) return status;
    
    return HAL_OK;
}

/**
 * @brief ADC值轉換為PWM佔空比
 * @param adc_val ADC原始值
 * @return uint32_t PWM佔空比 (0-100)
 */
uint32_t adc_to_pwm_duty(uint32_t adc_val)
{
    uint32_t max_adc_value = (1 << ADC_RESOLUTION) - 1;  /* 2^12 - 1 = 4095 */
    
    /* 線性映射: ADC值 -> PWM佔空比 (0-100%) */
    uint32_t duty = (adc_val * 100) / max_adc_value;
    
    /* 限制範圍 */
    if (duty > 100) duty = 100;
    
    return duty;
}

/**
 * @brief 發送調試信息
 * @param adc_val ADC值
 * @param duty PWM佔空比
 */
void send_debug_info(uint32_t adc_val, uint32_t duty)
{
    char buffer[16];
    
    debug_print("ADC: ");
    int_to_string(adc_val, buffer, 10);
    debug_print(buffer);
    
    debug_print(" (0x");
    int_to_string(adc_val, buffer, 16);
    debug_print(buffer);
    
    debug_print("), PWM: ");
    int_to_string(duty, buffer, 10);
    debug_print(buffer);
    debug_print("%\r\n");
}

/**
 * @brief 主函數
 * @return int 程式退出碼
 */
int main(void)
{
    hal_status_t status;
    uint32_t last_adc_value = 0xFFFFFFFF;  /* 用於檢測變化 */
    
    /* 初始化所有外設 */
    status = init_peripherals();
    if (status != HAL_OK) {
        /* 初始化失敗，進入無限循環 */
        while (1) {
            /* 可以添加錯誤指示，如LED閃爍 */
            hal_delay_ms(500);
        }
    }
    
    /* 發送啟動信息 */
    debug_print("\r\n=== ADC to PWM Control Demo ===\r\n");
    debug_print("Reading ADC channel and controlling PWM output\r\n");
    debug_print("ADC Resolution: ");
    char buffer[16];
    int_to_string(ADC_RESOLUTION, buffer, 10);
    debug_print(buffer);
    debug_print(" bits\r\n");
    
    debug_print("PWM Frequency: ");
    int_to_string(PWM_FREQUENCY, buffer, 10);
    debug_print(buffer);
    debug_print(" Hz\r\n\r\n");
    
    /* 主循環 */
    while (1) {
        /* 讀取ADC值 */
        adc_value = hal_adc_read(ADC_INSTANCE, ADC_CHANNEL);
        
        /* 檢查ADC值是否有顯著變化 (避免頻繁更新) */
        uint32_t adc_diff = (adc_value > last_adc_value) ? 
                           (adc_value - last_adc_value) : 
                           (last_adc_value - adc_value);
        
        if (adc_diff > 10 || last_adc_value == 0xFFFFFFFF) {  /* 變化超過10個LSB */
            /* 轉換為PWM佔空比 */
            pwm_duty = adc_to_pwm_duty(adc_value);
            
            /* 更新PWM輸出 */
            status = hal_pwm_set_duty_cycle(PWM_INSTANCE, PWM_CHANNEL, pwm_duty);
            
            if (status == HAL_OK) {
                /* 發送調試信息 */
                send_debug_info(adc_value, pwm_duty);
                last_adc_value = adc_value;
            } else {
                debug_print("PWM update failed\r\n");
            }
        }
        
        /* 延遲一段時間再次採樣 */
        hal_delay_ms(SAMPLE_INTERVAL_MS);
    }
    
    return 0;
}
