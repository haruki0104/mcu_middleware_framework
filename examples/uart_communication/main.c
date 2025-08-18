/**
 * @file main.c
 * @brief UART通訊範例
 * @description 展示如何使用統一HAL API進行UART通訊
 * @version 1.0
 * @date 2024
 */

#include "hal.h"
#include "platform_config.h"
#include <string.h>
#include <stdio.h>

/* UART配置 */
#define UART_INSTANCE   0
#define UART_BAUDRATE   115200
#define UART_TIMEOUT    1000

/* 緩衝區大小 */
#define TX_BUFFER_SIZE  256
#define RX_BUFFER_SIZE  256

/* 全局變量 */
static char tx_buffer[TX_BUFFER_SIZE];
static char rx_buffer[RX_BUFFER_SIZE];

/**
 * @brief 發送字符串
 * @param str 要發送的字符串
 * @return hal_status_t 發送狀態
 */
hal_status_t uart_send_string(const char* str)
{
    uint16_t len = strlen(str);
    return hal_uart_transmit(UART_INSTANCE, (const uint8_t*)str, len, UART_TIMEOUT);
}

/**
 * @brief 發送格式化字符串
 * @param format 格式字符串
 * @param ... 參數列表
 * @return hal_status_t 發送狀態
 */
hal_status_t uart_printf(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    
    int len = vsnprintf(tx_buffer, TX_BUFFER_SIZE, format, args);
    va_end(args);
    
    if (len > 0 && len < TX_BUFFER_SIZE) {
        return hal_uart_transmit(UART_INSTANCE, (const uint8_t*)tx_buffer, len, UART_TIMEOUT);
    }
    
    return HAL_ERROR;
}

/**
 * @brief 接收一行數據
 * @param buffer 接收緩衝區
 * @param max_len 最大長度
 * @param timeout 超時時間
 * @return hal_status_t 接收狀態
 */
hal_status_t uart_receive_line(char* buffer, uint16_t max_len, uint32_t timeout)
{
    uint16_t index = 0;
    uint8_t ch;
    hal_status_t status;
    
    while (index < (max_len - 1)) {
        status = hal_uart_receive(UART_INSTANCE, &ch, 1, timeout);
        
        if (status != HAL_OK) {
            return status;
        }
        
        /* 回顯字符 */
        hal_uart_transmit(UART_INSTANCE, &ch, 1, UART_TIMEOUT);
        
        if (ch == '\r' || ch == '\n') {
            /* 遇到換行符，結束接收 */
            break;
        } else if (ch == '\b' || ch == 0x7F) {
            /* 退格處理 */
            if (index > 0) {
                index--;
                uart_send_string(" \b");  /* 清除字符 */
            }
        } else {
            /* 正常字符 */
            buffer[index++] = ch;
        }
    }
    
    buffer[index] = '\0';
    uart_send_string("\r\n");
    
    return HAL_OK;
}

/**
 * @brief 處理接收到的命令
 * @param cmd 命令字符串
 */
void process_command(const char* cmd)
{
    if (strcmp(cmd, "help") == 0) {
        uart_send_string("Available commands:\r\n");
        uart_send_string("  help    - Show this help\r\n");
        uart_send_string("  info    - Show system information\r\n");
        uart_send_string("  led on  - Turn on LED\r\n");
        uart_send_string("  led off - Turn off LED\r\n");
        uart_send_string("  reset   - Reset system\r\n");
        
    } else if (strcmp(cmd, "info") == 0) {
        hal_system_clocks_t clocks;
        hal_system_get_clocks(&clocks);
        
        uart_printf("System Information:\r\n");
        uart_printf("  Platform: %s\r\n", PLATFORM_NAME);
        uart_printf("  SYSCLK: %lu Hz\r\n", clocks.sysclk_freq);
        uart_printf("  HCLK: %lu Hz\r\n", clocks.hclk_freq);
        uart_printf("  PCLK: %lu Hz\r\n", clocks.pclk_freq);
        uart_printf("  Framework Version: %s\r\n", HAL_VERSION_STRING);
        
    } else if (strcmp(cmd, "led on") == 0) {
        hal_gpio_write(HAL_GPIO_PORT_A, 0, true);
        uart_send_string("LED turned ON\r\n");
        
    } else if (strcmp(cmd, "led off") == 0) {
        hal_gpio_write(HAL_GPIO_PORT_A, 0, false);
        uart_send_string("LED turned OFF\r\n");
        
    } else if (strcmp(cmd, "reset") == 0) {
        uart_send_string("Resetting system...\r\n");
        hal_delay_ms(100);
        /* 這裡可以添加系統重置代碼 */
        
    } else if (strlen(cmd) == 0) {
        /* 空命令，不做任何事 */
        
    } else {
        uart_printf("Unknown command: %s\r\n", cmd);
        uart_send_string("Type 'help' for available commands\r\n");
    }
}

/**
 * @brief 主函數
 * @return int 程式退出碼
 */
int main(void)
{
    hal_status_t status;
    
    /* 系統初始化 */
    status = hal_system_init();
    if (status != HAL_OK) {
        while (1);
    }
    
    /* 配置系統時鐘 */
    status = hal_system_clock_config();
    if (status != HAL_OK) {
        while (1);
    }
    
    /* 配置UART */
    hal_uart_config_t uart_config = {
        .baudrate = UART_BAUDRATE,
        .databits = 8,
        .stopbits = 1,
        .parity = 0  /* 無校驗 */
    };
    
    status = hal_uart_init(UART_INSTANCE, &uart_config);
    if (status != HAL_OK) {
        while (1);
    }
    
    /* 配置LED GPIO */
    hal_gpio_config_t led_config = {
        .pin = 0,
        .mode = HAL_GPIO_MODE_OUTPUT,
        .pull = HAL_GPIO_PULL_NONE,
        .speed = 0
    };
    
    hal_gpio_init(HAL_GPIO_PORT_A, &led_config);
    hal_gpio_write(HAL_GPIO_PORT_A, 0, false);  /* LED初始關閉 */
    
    /* 發送歡迎信息 */
    uart_send_string("\r\n");
    uart_send_string("======================================\r\n");
    uart_send_string("  MCU Middleware Framework Demo\r\n");
    uart_printf("  Platform: %s\r\n", PLATFORM_NAME);
    uart_printf("  Version: %s\r\n", HAL_VERSION_STRING);
    uart_send_string("======================================\r\n");
    uart_send_string("Type 'help' for available commands\r\n");
    uart_send_string("\r\n> ");
    
    /* 主循環 */
    while (1) {
        /* 接收命令 */
        status = uart_receive_line(rx_buffer, RX_BUFFER_SIZE, HAL_MAX_TIMEOUT);
        
        if (status == HAL_OK) {
            /* 處理命令 */
            process_command(rx_buffer);
            
            /* 顯示提示符 */
            uart_send_string("> ");
        } else if (status == HAL_TIMEOUT) {
            /* 超時，繼續等待 */
            continue;
        } else {
            /* 其他錯誤 */
            uart_send_string("UART Error\r\n> ");
        }
    }
    
    return 0;
}
