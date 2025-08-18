/**
 * @file main.c
 * @brief 基本GPIO控制範例
 * @description 展示如何使用統一HAL API控制GPIO
 * @version 1.0
 * @date 2024
 */

#include "hal.h"
#include "platform_config.h"
#include <stdbool.h>

/* GPIO配置 */
#define LED_PORT        HAL_GPIO_PORT_A
#define LED_PIN         0
#define BUTTON_PORT     HAL_GPIO_PORT_A
#define BUTTON_PIN      1

/* 延遲時間 (毫秒) */
#define BLINK_DELAY_MS  500

/**
 * @brief 主函數
 * @return int 程式退出碼
 */
int main(void)
{
    hal_status_t status;
    bool button_state = false;
    bool led_state = false;
    
    /* 系統初始化 */
    status = hal_system_init();
    if (status != HAL_OK) {
        /* 系統初始化失敗 */
        while (1);
    }
    
    /* 配置系統時鐘 */
    status = hal_system_clock_config();
    if (status != HAL_OK) {
        /* 時鐘配置失敗 */
        while (1);
    }
    
    /* 配置LED GPIO (輸出) */
    hal_gpio_config_t led_config = {
        .pin = LED_PIN,
        .mode = HAL_GPIO_MODE_OUTPUT,
        .pull = HAL_GPIO_PULL_NONE,
        .speed = 0  /* 低速 */
    };
    
    status = hal_gpio_init(LED_PORT, &led_config);
    if (status != HAL_OK) {
        /* GPIO初始化失敗 */
        while (1);
    }
    
    /* 配置按鈕GPIO (輸入) */
    hal_gpio_config_t button_config = {
        .pin = BUTTON_PIN,
        .mode = HAL_GPIO_MODE_INPUT,
        .pull = HAL_GPIO_PULL_UP,
        .speed = 0
    };
    
    status = hal_gpio_init(BUTTON_PORT, &button_config);
    if (status != HAL_OK) {
        /* GPIO初始化失敗 */
        while (1);
    }
    
    /* 初始化LED狀態 */
    hal_gpio_write(LED_PORT, LED_PIN, false);
    
    /* 主循環 */
    while (1) {
        /* 讀取按鈕狀態 */
        button_state = hal_gpio_read(BUTTON_PORT, BUTTON_PIN);
        
        if (!button_state) {  /* 按鈕按下 (低電平) */
            /* 切換LED狀態 */
            led_state = !led_state;
            hal_gpio_write(LED_PORT, LED_PIN, led_state);
            
            /* 等待按鈕釋放 */
            while (!hal_gpio_read(BUTTON_PORT, BUTTON_PIN)) {
                hal_delay_ms(10);
            }
        } else {
            /* 按鈕未按下，LED閃爍 */
            hal_gpio_toggle(LED_PORT, LED_PIN);
        }
        
        /* 延遲 */
        hal_delay_ms(BLINK_DELAY_MS);
    }
    
    return 0;
}
