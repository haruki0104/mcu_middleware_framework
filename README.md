# MCU Middleware Framework

一個跨MCU廠商的middleware layer框架，讓開發者可以使用相同的原始碼在不同MCU廠商之間開發。

## 🚀 Quick Start with Docker

### Prerequisites
- Docker Engine 20.10+
- Docker Compose 2.0+
- 4GB RAM, 10GB disk space

### One-Command Setup
```bash
# Setup and start development environment
./scripts/docker-setup.sh setup && ./scripts/docker-setup.sh dev
```

### Build Firmware
```bash
# STM32 firmware
./scripts/docker-setup.sh build-fw -p stm32 -m STM32G474xx

# TI C2000 firmware  
./scripts/docker-setup.sh build-fw -p ti_c2000 -m F28P55x
```

## 🐳 Docker Deployment

This project supports complete containerization with multi-stage builds:

### 1. **Docker Container Setup** ✅
- Multi-stage Dockerfile with platform-specific toolchains
- Base Ubuntu 22.04 with essential development tools
- Separate stages for STM32 and TI C2000 development
- Production-ready minimal runtime image

### 2. **Multi-stage Docker Builds** ✅
- **Development**: Full interactive environment with all toolchains
- **STM32 Build**: ARM GCC toolchain with STM32Cube HAL
- **TI C2000 Build**: TI compiler with C2000Ware SDK
- **Testing**: Automated testing with static analysis
- **Production**: Minimal runtime for deployment

### 3. **Docker Compose Orchestration** ✅
- Multiple services for different development needs
- Volume management for persistent build artifacts
- Network configuration for debugging tools
- Environment-specific configurations

### 4. **CI/CD Pipeline** ✅
- GitHub Actions workflow with comprehensive testing
- Multi-platform build matrix (STM32, TI C2000)
- Automated security scanning and code quality checks
- Container registry publishing (GitHub Container Registry)
- Automated documentation generation and deployment

### Quick Docker Commands

```bash
# Development environment
docker-compose up mcu-dev

# Build for all platforms
docker-compose up multi-builder

# Run tests
docker-compose up tester

# Documentation server
docker-compose up docs

# Production deployment
docker-compose up production
```

## 支援的MCU

### TI C2000系列
- F28p55x系列
- 使用Code Composer Studio (CCS)
- 支援C2000Ware SDK

### STMicroelectronics
- STM32G474系列
- 使用STM32CubeIDE或Keil MDK
- 支援STM32Cube HAL

## 框架特色

- **硬體抽象層(HAL)**: 統一的API接口
- **跨平台構建**: 支援多種toolchain
- **自動化燒錄**: 整合各廠商燒錄工具
- **配置管理**: 支援不同硬體配置
- **模組化設計**: 易於擴展新的MCU
- **🐳 容器化部署**: 完整的Docker支援和CI/CD流程

## 目錄結構

```
mcu_middleware_framework/
├── core/                    # 核心抽象層
├── platforms/              # 各廠商MCU支援
│   ├── ti_c2000/           # TI C2000系列支援
│   └── stm32/              # STM32系列支援
├── examples/               # 範例程式
├── tools/                  # 構建和燒錄工具
├── docs/                   # 文檔
├── Dockerfile              # 🐳 多階段Docker構建
├── docker-compose.yml      # 🐳 服務編排配置
├── .github/workflows/      # 🚀 CI/CD流程
└── scripts/                # 🛠️ 部署腳本
```

## 🛠️ 傳統開發方式

### 快速開始

1. 選擇目標MCU平台
2. 配置硬體設定
3. 使用統一API開發
4. 構建和燒錄

### 構建命令
```bash
# STM32版本
python3 tools/build_system/build.py --platform STM32 --mcu STM32G474xx

# TI C2000版本
python3 tools/build_system/build.py --platform TI_C2000 --mcu F28P55x
```

### 燒錄韌體
```bash
# STM32燒錄
python3 tools/flash/flash_tool.py --platform STM32 --mcu STM32G474xx --firmware firmware.hex

# TI C2000燒錄
python3 tools/flash/flash_tool.py --platform TI_C2000 --mcu F28P55x --firmware firmware.out
```

## 📚 文檔

- [Getting Started Guide](docs/getting_started.md) - 快速開始指南
- [API Reference](docs/api_reference.md) - API參考文檔
- [🐳 Docker Deployment Guide](docs/docker-deployment.md) - 容器化部署指南

## 🔧 開發範例

### 基本用法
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

## 🚀 CI/CD 功能

- **自動化構建**: 支援多平台同時構建
- **品質檢查**: 靜態分析、代碼格式檢查
- **安全掃描**: 容器漏洞掃描、依賴審計
- **自動測試**: 單元測試、整合測試
- **文檔生成**: API文檔自動生成和部署
- **發布管理**: 自動版本標籤和發布

## 🌟 容器化優勢

### 開發效率
- **一致性環境**: 消除"在我的機器上可以運行"問題
- **快速設置**: 一鍵式開發環境部署
- **隔離性**: 不同項目間的工具鏈隔離

### 部署便利
- **可移植性**: 跨平台部署支援
- **擴展性**: 容易水平擴展和負載均衡
- **維護性**: 簡化的更新和回滾流程

### 品質保證
- **自動化測試**: 持續集成和持續部署
- **安全性**: 容器安全掃描和合規檢查
- **監控**: 完整的日誌和監控支援

## 📊 支援的部署環境

- **🏠 本地開發**: Docker Compose本地開發環境
- **☁️ 雲端部署**: Kubernetes、Docker Swarm支援
- **🔄 CI/CD**: GitHub Actions自動化流程
- **📦 容器註冊**: GitHub Container Registry
- **📖 文檔託管**: GitHub Pages自動部署

詳細使用說明請參考 `docs/` 目錄。

---

**MCU Middleware Framework** - 讓跨平台MCU開發變得簡單，現在支援完整的容器化部署！ 🐳🚀