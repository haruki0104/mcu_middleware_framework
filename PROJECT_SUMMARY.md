# MCU Middleware Framework - 專案總結

## 專案概述

本專案成功建立了一個跨MCU廠商的middleware layer框架，讓開發者可以使用相同的原始碼在不同MCU廠商之間開發。框架支援TI C2000系列（F28p55x）和STM32G474等MCU，提供統一的開發接口。

## 主要特色

### 🔧 統一硬體抽象層 (HAL)
- 提供跨平台的統一API接口
- 支援GPIO、UART、SPI、I2C、ADC、PWM等常用外設
- 平台自動檢測和配置

### 🏗️ 跨平台構建系統
- 基於CMake的模組化構建系統
- 支援TI C2000和STM32工具鏈
- 自動化的Python構建腳本

### 📱 整合燒錄工具
- 支援多種調試器和燒錄工具
- TI C2000: Uniflash, DSS
- STM32: ST-Link, OpenOCD, STM32CubeProgrammer
- 自動檢測連接的調試器

### 📚 完整文檔和範例
- 詳細的API參考文檔
- 快速開始指南
- 三個實用範例程式

## 專案結構

```
mcu_middleware_framework/
├── core/                    # 核心抽象層
│   ├── hal.h               # 統一HAL接口定義
│   ├── hal.c               # HAL接口實現
│   └── platform_config.h   # 平台配置
├── platforms/              # 各廠商MCU支援
│   ├── ti_c2000/          # TI C2000系列支援
│   │   ├── ti_c2000_hal.h
│   │   └── ti_c2000_hal.c
│   └── stm32/             # STM32系列支援
│       ├── stm32_hal.h
│       └── stm32_hal.c
├── examples/              # 範例程式
│   ├── basic_gpio/        # 基本GPIO控制
│   ├── uart_communication/# UART通訊範例
│   └── adc_pwm_control/   # ADC和PWM控制
├── tools/                 # 開發工具
│   ├── build_system/      # 構建系統
│   │   ├── CMakeLists.txt
│   │   ├── build.py       # 構建腳本
│   │   └── cmake/         # 平台特定配置
│   └── flash/            # 燒錄工具
│       └── flash_tool.py  # 燒錄腳本
├── docs/                 # 文檔
│   ├── getting_started.md # 快速開始指南
│   └── api_reference.md   # API參考文檔
└── README.md             # 專案說明
```

## 支援的平台

### TI C2000系列
- **MCU**: F28p55x系列
- **開發環境**: Code Composer Studio (CCS)
- **SDK**: C2000Ware
- **調試器**: XDS110/XDS100等
- **燒錄工具**: Uniflash, DSS

### STMicroelectronics STM32
- **MCU**: STM32G474系列
- **開發環境**: STM32CubeIDE, Keil MDK
- **SDK**: STM32Cube HAL
- **調試器**: ST-Link, J-Link
- **燒錄工具**: OpenOCD, ST-Link tools, STM32CubeProgrammer

## 核心API功能

### 系統管理
- `hal_system_init()` - 系統初始化
- `hal_system_clock_config()` - 時鐘配置
- `hal_system_get_clocks()` - 獲取時鐘信息

### GPIO控制
- `hal_gpio_init()` - GPIO初始化
- `hal_gpio_write()` - GPIO輸出
- `hal_gpio_read()` - GPIO輸入
- `hal_gpio_toggle()` - GPIO切換

### 通訊接口
- **UART**: 串列通訊支援
- **SPI**: 高速同步通訊
- **I2C**: 雙線式通訊協議

### 類比功能
- **ADC**: 類比數位轉換
- **PWM**: 脈寬調變輸出

### 工具函數
- 延遲函數 (`hal_delay_ms()`, `hal_delay_us()`)
- 中斷控制 (`hal_interrupt_enable()`, `hal_interrupt_disable()`)

## 範例程式

### 1. basic_gpio
- **功能**: 基本GPIO控制
- **特色**: LED控制、按鈕讀取
- **適用**: 初學者入門

### 2. uart_communication
- **功能**: UART通訊和命令行界面
- **特色**: 互動式命令處理、系統信息顯示
- **適用**: 調試和通訊應用

### 3. adc_pwm_control
- **功能**: ADC採樣控制PWM輸出
- **特色**: 類比信號處理、即時控制
- **適用**: 感測器和控制應用

## 使用方式

### 1. 快速構建
```bash
# STM32版本
python3 tools/build_system/build.py --platform STM32 --mcu STM32G474xx

# TI C2000版本
python3 tools/build_system/build.py --platform TI_C2000 --mcu F28P55x
```

### 2. 燒錄韌體
```bash
# STM32燒錄
python3 tools/flash/flash_tool.py --platform STM32 --mcu STM32G474xx --firmware firmware.hex

# TI C2000燒錄
python3 tools/flash/flash_tool.py --platform TI_C2000 --mcu F28P55x --firmware firmware.out
```

### 3. 開發應用
```c
#include "hal.h"
#include "platform_config.h"

int main(void) {
    // 系統初始化
    hal_system_init();
    hal_system_clock_config();
    
    // 您的應用程式碼...
    
    return 0;
}
```

## 優勢特點

### 🚀 開發效率
- **統一API**: 一次學習，多平台使用
- **自動化工具**: 簡化構建和燒錄流程
- **豐富範例**: 快速上手和參考

### 🔧 擴展性
- **模組化設計**: 易於添加新平台支援
- **可配置**: 支援不同硬體配置
- **開放架構**: 方便客製化和優化

### 📈 可維護性
- **清晰架構**: 分層設計，職責分明
- **完整文檔**: 詳細的API和使用說明
- **標準化**: 統一的編碼規範和接口

## 未來擴展計畫

### 新平台支援
- Microchip PIC32系列
- Nordic nRF系列
- Espressif ESP32系列

### 功能增強
- RTOS支援
- 網路通訊協議
- 檔案系統支援
- 加密和安全功能

### 工具改進
- 圖形化配置工具
- 即時調試支援
- 性能分析工具

## 技術規格

- **C標準**: C99
- **最小RAM需求**: 4KB
- **最小Flash需求**: 16KB
- **支援的編譯器**: 
  - TI C2000 Compiler
  - ARM GCC
  - Keil MDK

## 授權和貢獻

本專案採用開源授權，歡迎社群貢獻和改進。

## 聯絡資訊

如有問題或建議，請通過以下方式聯絡：
- GitHub Issues
- 技術文檔
- 開發者社群

---

**MCU Middleware Framework** - 讓跨平台MCU開發變得簡單！
