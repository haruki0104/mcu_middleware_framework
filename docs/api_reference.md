# MCU Middleware Framework - API參考文檔

## 概述

本文檔詳細描述了MCU Middleware Framework提供的所有API接口。這些API提供了跨平台的硬體抽象，讓開發者能夠使用統一的接口控制不同廠商的MCU。

## 核心數據類型

### hal_status_t
```c
typedef enum {
    HAL_OK = 0,         // 操作成功
    HAL_ERROR,          // 一般錯誤
    HAL_BUSY,           // 資源忙碌
    HAL_TIMEOUT,        // 超時
    HAL_INVALID_PARAM   // 無效參數
} hal_status_t;
```

### hal_system_clocks_t
```c
typedef struct {
    uint32_t sysclk_freq;   // 系統時鐘頻率 (Hz)
    uint32_t hclk_freq;     // AHB時鐘頻率 (Hz)
    uint32_t pclk_freq;     // APB時鐘頻率 (Hz)
} hal_system_clocks_t;
```

## 系統管理API

### hal_system_init()
```c
hal_status_t hal_system_init(void);
```
**描述**: 初始化MCU系統，包括基本的硬體設置。

**返回值**: 
- `HAL_OK`: 初始化成功
- `HAL_ERROR`: 初始化失敗

**使用範例**:
```c
if (hal_system_init() != HAL_OK) {
    // 處理初始化錯誤
    while(1);
}
```

### hal_system_clock_config()
```c
hal_status_t hal_system_clock_config(void);
```
**描述**: 配置系統時鐘。不同平台會設置為適合的時鐘頻率。

**返回值**: 
- `HAL_OK`: 配置成功
- `HAL_ERROR`: 配置失敗

### hal_system_get_clocks()
```c
void hal_system_get_clocks(hal_system_clocks_t *clocks);
```
**描述**: 獲取當前系統時鐘頻率信息。

**參數**:
- `clocks`: 指向時鐘信息結構體的指針

**使用範例**:
```c
hal_system_clocks_t clocks;
hal_system_get_clocks(&clocks);
printf("SYSCLK: %lu Hz\n", clocks.sysclk_freq);
```

## GPIO API

### 數據類型

#### hal_gpio_mode_t
```c
typedef enum {
    HAL_GPIO_MODE_INPUT = 0,
    HAL_GPIO_MODE_OUTPUT,
    HAL_GPIO_MODE_AF,       // 複用功能
    HAL_GPIO_MODE_ANALOG
} hal_gpio_mode_t;
```

#### hal_gpio_pull_t
```c
typedef enum {
    HAL_GPIO_PULL_NONE = 0,
    HAL_GPIO_PULL_UP,
    HAL_GPIO_PULL_DOWN
} hal_gpio_pull_t;
```

#### hal_gpio_config_t
```c
typedef struct {
    uint32_t pin;               // GPIO引腳編號
    hal_gpio_mode_t mode;       // GPIO模式
    hal_gpio_pull_t pull;       // 上下拉配置
    uint32_t speed;             // 輸出速度 (平台相關)
} hal_gpio_config_t;
```

### GPIO函數

#### hal_gpio_init()
```c
hal_status_t hal_gpio_init(uint32_t gpio_port, const hal_gpio_config_t *config);
```
**描述**: 初始化指定的GPIO引腳。

**參數**:
- `gpio_port`: GPIO端口 (HAL_GPIO_PORT_A, HAL_GPIO_PORT_B等)
- `config`: GPIO配置結構體指針

**返回值**: HAL狀態碼

**使用範例**:
```c
hal_gpio_config_t led_config = {
    .pin = 0,
    .mode = HAL_GPIO_MODE_OUTPUT,
    .pull = HAL_GPIO_PULL_NONE,
    .speed = 0
};
hal_gpio_init(HAL_GPIO_PORT_A, &led_config);
```

#### hal_gpio_write()
```c
hal_status_t hal_gpio_write(uint32_t gpio_port, uint32_t pin, bool state);
```
**描述**: 設置GPIO輸出狀態。

**參數**:
- `gpio_port`: GPIO端口
- `pin`: 引腳編號
- `state`: 輸出狀態 (true=高電平, false=低電平)

#### hal_gpio_read()
```c
bool hal_gpio_read(uint32_t gpio_port, uint32_t pin);
```
**描述**: 讀取GPIO輸入狀態。

**返回值**: GPIO狀態 (true=高電平, false=低電平)

#### hal_gpio_toggle()
```c
hal_status_t hal_gpio_toggle(uint32_t gpio_port, uint32_t pin);
```
**描述**: 切換GPIO輸出狀態。

## UART API

### 數據類型

#### hal_uart_config_t
```c
typedef struct {
    uint32_t baudrate;      // 波特率
    uint32_t databits;      // 數據位數 (通常為8)
    uint32_t stopbits;      // 停止位數 (通常為1)
    uint32_t parity;        // 校驗位 (0=無校驗)
} hal_uart_config_t;
```

### UART函數

#### hal_uart_init()
```c
hal_status_t hal_uart_init(uint32_t uart_instance, const hal_uart_config_t *config);
```
**描述**: 初始化UART外設。

**參數**:
- `uart_instance`: UART實例編號 (0, 1, 2...)
- `config`: UART配置結構體指針

#### hal_uart_transmit()
```c
hal_status_t hal_uart_transmit(uint32_t uart_instance, const uint8_t *data, uint16_t size, uint32_t timeout);
```
**描述**: 發送數據。

**參數**:
- `uart_instance`: UART實例編號
- `data`: 要發送的數據指針
- `size`: 數據大小 (字節)
- `timeout`: 超時時間 (毫秒)

#### hal_uart_receive()
```c
hal_status_t hal_uart_receive(uint32_t uart_instance, uint8_t *data, uint16_t size, uint32_t timeout);
```
**描述**: 接收數據。

**參數**:
- `uart_instance`: UART實例編號
- `data`: 接收緩衝區指針
- `size`: 要接收的數據大小 (字節)
- `timeout`: 超時時間 (毫秒)

## SPI API

### 數據類型

#### hal_spi_mode_t
```c
typedef enum {
    HAL_SPI_MODE_MASTER = 0,
    HAL_SPI_MODE_SLAVE
} hal_spi_mode_t;
```

#### hal_spi_config_t
```c
typedef struct {
    hal_spi_mode_t mode;    // SPI模式 (主機/從機)
    uint32_t baudrate;      // 波特率
    uint32_t datasize;      // 數據位數 (8 or 16)
    uint32_t cpol;          // 時鐘極性
    uint32_t cpha;          // 時鐘相位
} hal_spi_config_t;
```

### SPI函數

#### hal_spi_init()
```c
hal_status_t hal_spi_init(uint32_t spi_instance, const hal_spi_config_t *config);
```

#### hal_spi_transmit()
```c
hal_status_t hal_spi_transmit(uint32_t spi_instance, const uint8_t *tx_data, uint16_t size, uint32_t timeout);
```

#### hal_spi_receive()
```c
hal_status_t hal_spi_receive(uint32_t spi_instance, uint8_t *rx_data, uint16_t size, uint32_t timeout);
```

#### hal_spi_transmit_receive()
```c
hal_status_t hal_spi_transmit_receive(uint32_t spi_instance, const uint8_t *tx_data, uint8_t *rx_data, uint16_t size, uint32_t timeout);
```

## I2C API

### 數據類型

#### hal_i2c_config_t
```c
typedef struct {
    uint32_t clockspeed;        // 時鐘速度 (Hz)
    uint32_t addressing_mode;   // 地址模式 (7位/10位)
} hal_i2c_config_t;
```

### I2C函數

#### hal_i2c_init()
```c
hal_status_t hal_i2c_init(uint32_t i2c_instance, const hal_i2c_config_t *config);
```

#### hal_i2c_master_transmit()
```c
hal_status_t hal_i2c_master_transmit(uint32_t i2c_instance, uint16_t dev_addr, const uint8_t *data, uint16_t size, uint32_t timeout);
```

#### hal_i2c_master_receive()
```c
hal_status_t hal_i2c_master_receive(uint32_t i2c_instance, uint16_t dev_addr, uint8_t *data, uint16_t size, uint32_t timeout);
```

## ADC API

### 數據類型

#### hal_adc_config_t
```c
typedef struct {
    uint32_t resolution;    // ADC解析度 (位數)
    uint32_t sampling_time; // 採樣時間
} hal_adc_config_t;
```

### ADC函數

#### hal_adc_init()
```c
hal_status_t hal_adc_init(uint32_t adc_instance, const hal_adc_config_t *config);
```

#### hal_adc_start()
```c
hal_status_t hal_adc_start(uint32_t adc_instance);
```

#### hal_adc_stop()
```c
hal_status_t hal_adc_stop(uint32_t adc_instance);
```

#### hal_adc_read()
```c
uint32_t hal_adc_read(uint32_t adc_instance, uint32_t channel);
```
**描述**: 讀取指定通道的ADC值。

**參數**:
- `adc_instance`: ADC實例編號
- `channel`: ADC通道編號

**返回值**: ADC轉換結果

## PWM API

### 數據類型

#### hal_pwm_config_t
```c
typedef struct {
    uint32_t frequency;     // PWM頻率 (Hz)
    uint32_t duty_cycle;    // 佔空比 (0-100)
    bool polarity;          // 極性 (true=正極性)
} hal_pwm_config_t;
```

### PWM函數

#### hal_pwm_init()
```c
hal_status_t hal_pwm_init(uint32_t pwm_instance, const hal_pwm_config_t *config);
```

#### hal_pwm_start()
```c
hal_status_t hal_pwm_start(uint32_t pwm_instance, uint32_t channel);
```

#### hal_pwm_stop()
```c
hal_status_t hal_pwm_stop(uint32_t pwm_instance, uint32_t channel);
```

#### hal_pwm_set_duty_cycle()
```c
hal_status_t hal_pwm_set_duty_cycle(uint32_t pwm_instance, uint32_t channel, uint32_t duty_cycle);
```
**描述**: 動態調整PWM佔空比。

**參數**:
- `pwm_instance`: PWM實例編號
- `channel`: PWM通道編號
- `duty_cycle`: 新的佔空比 (0-100)

## 工具函數

### hal_delay_ms()
```c
void hal_delay_ms(uint32_t ms);
```
**描述**: 毫秒延遲。

### hal_delay_us()
```c
void hal_delay_us(uint32_t us);
```
**描述**: 微秒延遲。

### hal_interrupt_enable()
```c
void hal_interrupt_enable(void);
```
**描述**: 啟用全局中斷。

### hal_interrupt_disable()
```c
void hal_interrupt_disable(void);
```
**描述**: 禁用全局中斷。

## 平台特定常數

### GPIO端口定義
```c
#define HAL_GPIO_PORT_A    0
#define HAL_GPIO_PORT_B    1
#define HAL_GPIO_PORT_C    2
// ... 更多端口 (依平台而定)
```

### 超時常數
```c
#define HAL_MAX_TIMEOUT         0xFFFFFFFFU
#define HAL_DEFAULT_TIMEOUT     5000U  // 5秒
```

## 錯誤處理

所有返回 `hal_status_t` 的函數都應該檢查返回值：

```c
hal_status_t status = hal_gpio_init(HAL_GPIO_PORT_A, &config);
if (status != HAL_OK) {
    // 錯誤處理
    switch (status) {
        case HAL_ERROR:
            // 一般錯誤
            break;
        case HAL_INVALID_PARAM:
            // 參數錯誤
            break;
        case HAL_TIMEOUT:
            // 超時
            break;
        default:
            // 未知錯誤
            break;
    }
}
```

## 平台差異

雖然API是統一的，但不同平台可能有以下差異：

1. **GPIO引腳數量**: 不同MCU的GPIO引腳數量不同
2. **外設實例數量**: UART、SPI、I2C等外設的數量因平台而異
3. **時鐘頻率**: 不同平台的最大時鐘頻率不同
4. **ADC解析度**: 某些平台可能支援不同的ADC解析度

詳細的平台特定信息請參考各平台的技術文檔。
