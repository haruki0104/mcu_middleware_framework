# MCU Middleware Framework - 快速開始指南

## 概述

MCU Middleware Framework 是一個跨MCU廠商的middleware layer框架，讓開發者可以使用相同的原始碼在不同MCU廠商之間開發。目前支援：

- **TI C2000系列**: F28p55x等
- **STMicroelectronics**: STM32G474等

## 系統需求

### 通用需求
- CMake 3.16或更高版本
- Python 3.6或更高版本
- Git

### TI C2000開發需求
- Code Composer Studio (CCS) 12.0或更高版本
- TI C2000 Compiler Tools
- C2000Ware SDK
- XDS調試器 (如LaunchPad內建的XDS110)

### STM32開發需求
- ARM GNU Toolchain (arm-none-eabi-gcc)
- STM32CubeIDE或獨立的STM32Cube HAL庫
- ST-Link調試器或J-Link調試器
- OpenOCD或STM32CubeProgrammer (用於燒錄)

## 快速安裝

### 1. 克隆專案

```bash
git clone <repository_url>
cd mcu_middleware_framework
```

### 2. 配置工具鏈路徑

編輯 `tools/build_system/build_config.json` 文件，設置工具鏈路徑：

```json
{
  "platforms": {
    "TI_C2000": {
      "toolchain_path": "/opt/ti/ccs/tools/compiler/ti-cgt-c2000",
      "c2000ware_path": "/opt/ti/c2000/C2000Ware"
    },
    "STM32": {
      "toolchain_path": "/usr/bin",
      "stm32cube_path": "/opt/STM32Cube/Repository/STM32Cube_FW_G4_V1.5.0"
    }
  }
}
```

### 3. 構建範例專案

#### 構建STM32版本：
```bash
cd tools/build_system
python3 build.py --platform STM32 --mcu STM32G474xx --build-type Debug
```

#### 構建TI C2000版本：
```bash
python3 build.py --platform TI_C2000 --mcu F28P55x --build-type Debug
```

### 4. 燒錄韌體

#### STM32燒錄：
```bash
cd ../flash
python3 flash_tool.py --platform STM32 --mcu STM32G474xx --firmware ../../build/STM32_STM32G474xx_Debug/basic_gpio.hex
```

#### TI C2000燒錄：
```bash
python3 flash_tool.py --platform TI_C2000 --mcu F28P55x --firmware ../../build/TI_C2000_F28P55x_Debug/basic_gpio.out
```

## 專案結構

```
mcu_middleware_framework/
├── core/                    # 核心HAL抽象層
│   ├── hal.h               # 統一HAL接口定義
│   └── platform_config.h   # 平台配置
├── platforms/              # 平台特定實現
│   ├── ti_c2000/          # TI C2000支援
│   │   ├── ti_c2000_hal.h
│   │   └── ti_c2000_hal.c
│   └── stm32/             # STM32支援
│       ├── stm32_hal.h
│       └── stm32_hal.c
├── examples/              # 範例程式
│   ├── basic_gpio/        # 基本GPIO控制
│   ├── uart_communication/# UART通訊
│   └── adc_pwm_control/   # ADC和PWM控制
├── tools/                 # 工具
│   ├── build_system/      # 構建系統
│   └── flash/            # 燒錄工具
└── docs/                 # 文檔
```

## 使用HAL API

### 1. 系統初始化

```c
#include "hal.h"
#include "platform_config.h"

int main(void)
{
    // 系統初始化
    if (hal_system_init() != HAL_OK) {
        // 錯誤處理
        while(1);
    }
    
    // 配置系統時鐘
    if (hal_system_clock_config() != HAL_OK) {
        // 錯誤處理
        while(1);
    }
    
    // 您的應用程式碼...
}
```

### 2. GPIO控制

```c
// 配置GPIO
hal_gpio_config_t gpio_config = {
    .pin = 0,
    .mode = HAL_GPIO_MODE_OUTPUT,
    .pull = HAL_GPIO_PULL_NONE,
    .speed = 0
};

hal_gpio_init(HAL_GPIO_PORT_A, &gpio_config);

// 控制GPIO
hal_gpio_write(HAL_GPIO_PORT_A, 0, true);   // 設置為高電平
hal_gpio_write(HAL_GPIO_PORT_A, 0, false);  // 設置為低電平
hal_gpio_toggle(HAL_GPIO_PORT_A, 0);        // 切換狀態

// 讀取GPIO
bool state = hal_gpio_read(HAL_GPIO_PORT_A, 1);
```

### 3. UART通訊

```c
// 配置UART
hal_uart_config_t uart_config = {
    .baudrate = 115200,
    .databits = 8,
    .stopbits = 1,
    .parity = 0
};

hal_uart_init(0, &uart_config);

// 發送數據
const char* message = "Hello, World!\r\n";
hal_uart_transmit(0, (const uint8_t*)message, strlen(message), 1000);

// 接收數據
uint8_t rx_buffer[64];
hal_uart_receive(0, rx_buffer, sizeof(rx_buffer), 5000);
```

### 4. ADC使用

```c
// 配置ADC
hal_adc_config_t adc_config = {
    .resolution = 12,
    .sampling_time = 15
};

hal_adc_init(0, &adc_config);
hal_adc_start(0);

// 讀取ADC值
uint32_t adc_value = hal_adc_read(0, 0);  // 讀取通道0
```

### 5. PWM控制

```c
// 配置PWM
hal_pwm_config_t pwm_config = {
    .frequency = 1000,      // 1kHz
    .duty_cycle = 50,       // 50%佔空比
    .polarity = true
};

hal_pwm_init(0, &pwm_config);
hal_pwm_start(0, 0);

// 動態調整佔空比
hal_pwm_set_duty_cycle(0, 0, 75);  // 設置為75%
```

## 範例程式說明

### basic_gpio
展示基本的GPIO輸入/輸出控制，包括LED控制和按鈕讀取。

### uart_communication  
展示UART通訊功能，實現一個簡單的命令行界面。

### adc_pwm_control
展示ADC採樣和PWM控制，實現模擬信號控制PWM輸出的功能。

## 故障排除

### 構建問題

1. **工具鏈未找到**
   - 檢查 `build_config.json` 中的路徑設置
   - 確認工具鏈已正確安裝

2. **SDK路徑錯誤**
   - 確認C2000Ware或STM32Cube HAL路徑正確
   - 檢查版本兼容性

### 燒錄問題

1. **調試器未檢測到**
   - 檢查USB連接
   - 確認調試器驅動已安裝
   - 使用 `--detect` 參數檢測調試器

2. **燒錄失敗**
   - 檢查目標板電源
   - 確認燒錄工具路徑正確
   - 嘗試不同的燒錄工具

## 下一步

- 查看 [API參考文檔](api_reference.md)
- 學習 [平台移植指南](porting_guide.md)
- 參考 [最佳實踐](best_practices.md)
