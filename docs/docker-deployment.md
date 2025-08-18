# Docker Deployment Guide

This guide covers deploying the MCU Middleware Framework using Docker containers across different environments.

## Table of Contents

1. [Quick Start](#quick-start)
2. [Docker Setup](#docker-setup)
3. [Multi-stage Builds](#multi-stage-builds)
4. [Docker Compose](#docker-compose)
5. [CI/CD Pipeline](#cicd-pipeline)
6. [Production Deployment](#production-deployment)
7. [Troubleshooting](#troubleshooting)

## Quick Start

### Prerequisites

- Docker Engine 20.10 or later
- Docker Compose 2.0 or later
- 4GB RAM minimum, 8GB recommended
- 10GB free disk space

### Basic Setup

1. **Clone and Setup**
   ```bash
   git clone <repository-url>
   cd mcu_middleware_framework
   ./scripts/docker-setup.sh setup
   ```

2. **Start Development Environment**
   ```bash
   ./scripts/docker-setup.sh dev
   ```

3. **Build Firmware**
   ```bash
   # STM32 build
   ./scripts/docker-setup.sh build-fw -p stm32 -m STM32G474xx
   
   # TI C2000 build
   ./scripts/docker-setup.sh build-fw -p ti_c2000 -m F28P55x
   ```

## Docker Setup

### Phase 1: Container Setup

The framework uses a multi-stage Dockerfile that provides different environments:

#### Base Image
- **Ubuntu 22.04 LTS** - Stable, long-term support
- **Essential tools**: build-essential, cmake, git, python3
- **Common dependencies**: Cross-platform development tools

#### Development Image
```dockerfile
FROM base AS development
# Full development environment with both toolchains
# Interactive debugging and development tools
# All source code and documentation
```

#### Production Image
```dockerfile
FROM ubuntu:22.04 AS production
# Minimal runtime environment
# Pre-built binaries and essential tools only
# Optimized for deployment
```

### Build the Images

```bash
# Build all images
docker-compose build

# Build specific image
docker build --target development -t mcu-middleware:dev .
docker build --target production -t mcu-middleware:prod .
```

## Multi-stage Builds

### Phase 2: Multi-stage Docker Builds

The framework supports multiple build stages for different platforms:

#### 1. STM32 Build Stage
```dockerfile
FROM stm32-toolchain AS stm32-build
# ARM GCC toolchain
# STM32Cube HAL libraries
# OpenOCD for debugging
# Pre-built STM32 examples
```

#### 2. TI C2000 Build Stage
```dockerfile
FROM ti-c2000-toolchain AS ti-c2000-build
# TI C2000 compiler toolchain
# C2000Ware SDK
# Code Composer Studio tools
# Pre-built TI examples
```

#### 3. Testing Stage
```dockerfile
FROM development AS testing
# Testing frameworks (pytest, cppcheck)
# Static analysis tools
# Coverage reporting
# Automated test execution
```

### Platform-Specific Builds

```bash
# Build for specific platform
docker build --target stm32-build -t mcu-middleware:stm32 .
docker build --target ti-c2000-build -t mcu-middleware:ti-c2000 .

# Multi-platform build
docker buildx build --platform linux/amd64,linux/arm64 -t mcu-middleware:multi .
```

## Docker Compose

### Phase 3: Docker Compose Orchestration

The `docker-compose.yml` provides multiple services for different use cases:

#### Core Services

1. **Development Service** (`mcu-dev`)
   - Interactive development environment
   - Volume mounts for live code editing
   - Hardware device access for debugging
   - Port forwarding for debugging tools

2. **Build Services**
   - `stm32-builder`: Dedicated STM32 builds
   - `ti-c2000-builder`: Dedicated TI C2000 builds
   - `multi-builder`: Cross-platform builds

3. **Testing Service** (`tester`)
   - Automated testing and validation
   - Static analysis and code quality checks
   - Test report generation

4. **Documentation Service** (`docs`)
   - Live documentation server
   - API documentation generation
   - Documentation hosting

### Service Configuration

```yaml
# Example service configuration
services:
  mcu-dev:
    build:
      context: .
      target: development
    volumes:
      - .:/workspace
      - /dev:/dev  # Hardware access
    privileged: true
    ports:
      - "3333:3333"  # OpenOCD
      - "4444:4444"  # Telnet
```

### Usage Examples

```bash
# Start development environment
docker-compose up mcu-dev

# Build STM32 firmware
PLATFORM=stm32 TARGET_MCU=STM32G474xx docker-compose up stm32-builder

# Run tests
docker-compose up tester

# Start documentation server
docker-compose up docs

# Build for all platforms
docker-compose up multi-builder
```

### Environment Variables

Create a `.env` file to customize your environment:

```bash
# Platform settings
PLATFORM=stm32
BUILD_TYPE=Debug
TARGET_MCU=STM32G474xx

# User settings
USER_ID=1000
GROUP_ID=1000

# Toolchain paths
ARM_TOOLCHAIN_PATH=/usr/bin
STM32CUBE_HAL_PATH=/opt/STM32Cube
TI_C2000_TOOLCHAIN_PATH=/opt/ti/ccs
C2000WARE_PATH=/opt/ti/c2000/C2000Ware
```

## CI/CD Pipeline

### Phase 4: CI/CD Integration

The framework includes a comprehensive GitHub Actions workflow:

#### Pipeline Stages

1. **Code Quality**
   - Static analysis (cppcheck, cpplint)
   - Code formatting checks
   - Python linting (flake8, black)

2. **Build Matrix**
   - Multi-platform builds (STM32, TI C2000)
   - Multiple configurations (Debug/Release)
   - Artifact generation and storage

3. **Testing**
   - Unit tests and integration tests
   - Hardware-in-the-loop testing (if available)
   - Coverage reporting

4. **Security**
   - Vulnerability scanning (Trivy)
   - Container security analysis
   - Dependency auditing

5. **Documentation**
   - API documentation generation (Doxygen)
   - User documentation (MkDocs)
   - GitHub Pages deployment

6. **Release**
   - Container registry publishing
   - GitHub releases with artifacts
   - Semantic versioning

#### Workflow Triggers

```yaml
on:
  push:
    branches: [ main, develop, 'feature/*' ]
    tags: [ 'v*' ]
  pull_request:
    branches: [ main, develop ]
  schedule:
    - cron: '0 2 * * *'  # Nightly builds
  workflow_dispatch:      # Manual triggers
```

#### Container Registry

Images are automatically published to GitHub Container Registry:

```bash
# Pull development image
docker pull ghcr.io/your-org/mcu-middleware:dev

# Pull production image
docker pull ghcr.io/your-org/mcu-middleware:production

# Pull specific version
docker pull ghcr.io/your-org/mcu-middleware:v1.0.0
```

## Production Deployment

### Deployment Strategies

#### 1. Single Container Deployment

```bash
# Run production container
docker run -d \
  --name mcu-middleware-prod \
  --restart unless-stopped \
  -p 3333:3333 \
  -v /dev:/dev \
  --privileged \
  ghcr.io/your-org/mcu-middleware:production
```

#### 2. Docker Compose Production

```yaml
# docker-compose.prod.yml
version: '3.8'
services:
  mcu-middleware:
    image: ghcr.io/your-org/mcu-middleware:production
    restart: unless-stopped
    ports:
      - "3333:3333"
    volumes:
      - production-data:/workspace/data
    environment:
      - DEPLOYMENT_ENV=production
```

#### 3. Kubernetes Deployment

```yaml
# k8s-deployment.yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: mcu-middleware
spec:
  replicas: 2
  selector:
    matchLabels:
      app: mcu-middleware
  template:
    metadata:
      labels:
        app: mcu-middleware
    spec:
      containers:
      - name: mcu-middleware
        image: ghcr.io/your-org/mcu-middleware:production
        ports:
        - containerPort: 3333
        resources:
          requests:
            memory: "512Mi"
            cpu: "250m"
          limits:
            memory: "1Gi"
            cpu: "500m"
```

### Environment-Specific Configurations

#### Development
- Full toolchains and debugging tools
- Live code mounting
- Interactive access
- Hardware device access

#### Staging
- Production-like environment
- Automated testing
- Performance monitoring
- Integration testing

#### Production
- Minimal runtime image
- Security hardening
- Resource limits
- Health monitoring

### Monitoring and Logging

```bash
# View container logs
docker logs mcu-middleware-prod

# Monitor resource usage
docker stats mcu-middleware-prod

# Health check
docker exec mcu-middleware-prod python3 tools/flash/flash_tool.py --help
```

## Hardware Integration

### USB Device Access

For hardware debugging and flashing:

```bash
# Find connected devices
lsusb

# Run with device access
docker run --rm -it \
  --device=/dev/ttyUSB0 \
  --device=/dev/ttyACM0 \
  -v /dev/bus/usb:/dev/bus/usb \
  mcu-middleware:dev
```

### Debugger Support

#### ST-Link (STM32)
```bash
# ST-Link access
docker run --rm -it \
  --privileged \
  -v /dev:/dev \
  mcu-middleware:dev \
  st-info --probe
```

#### J-Link
```bash
# J-Link access
docker run --rm -it \
  --privileged \
  -v /dev:/dev \
  -p 2331:2331 \
  mcu-middleware:dev \
  JLinkGDBServer -device STM32G474RE -if SWD
```

## Troubleshooting

### Common Issues

#### 1. Permission Denied for USB Devices

```bash
# Add user to dialout group
sudo usermod -a -G dialout $USER

# Or run with privileged mode
docker run --privileged ...
```

#### 2. Build Failures

```bash
# Check build logs
docker-compose logs stm32-builder

# Clean and rebuild
docker-compose down
docker-compose build --no-cache
```

#### 3. Toolchain Issues

```bash
# Verify toolchain paths
docker run --rm mcu-middleware:dev which arm-none-eabi-gcc

# Check environment variables
docker run --rm mcu-middleware:dev env | grep TOOLCHAIN
```

#### 4. Memory Issues

```bash
# Increase Docker memory limit
# Docker Desktop: Settings > Resources > Memory

# Check container memory usage
docker stats
```

### Debug Commands

```bash
# Interactive debugging
docker run --rm -it mcu-middleware:dev bash

# Check build configuration
make TARGET_PLATFORM=STM32 debug

# Verify platform support
python3 tools/build_system/build.py --list

# Test Docker setup
./scripts/docker-setup.sh status
```

### Performance Optimization

#### Build Performance
- Use BuildKit for faster builds
- Leverage build cache
- Multi-stage build optimization
- Parallel builds with `-j$(nproc)`

#### Runtime Performance
- Resource limits and requests
- Volume mount optimization
- Network configuration
- Container image optimization

### Security Considerations

#### Container Security
- Non-root user execution
- Minimal base images
- Regular security updates
- Vulnerability scanning

#### Access Control
- Restricted device access
- Network segmentation
- Secret management
- Audit logging

## Best Practices

### Development
1. Use volume mounts for source code
2. Leverage hot reloading for documentation
3. Use interactive containers for debugging
4. Maintain separate environments for different platforms

### Production
1. Use minimal production images
2. Implement health checks
3. Configure resource limits
4. Enable logging and monitoring
5. Regular security updates

### CI/CD
1. Cache Docker layers
2. Parallel builds for multiple platforms
3. Comprehensive testing pipeline
4. Automated security scanning
5. Semantic versioning for releases

This deployment guide provides a complete containerization solution for the MCU Middleware Framework, supporting development, testing, and production environments across multiple platforms.
