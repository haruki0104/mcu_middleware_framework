# Multi-stage Dockerfile for MCU Middleware Framework
# Supports STM32 and TI C2000 platforms

# =============================================================================
# Base stage - Common dependencies and tools
# =============================================================================
FROM ubuntu:22.04 AS base

# Avoid interactive prompts during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Install basic system dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    wget \
    curl \
    unzip \
    python3 \
    python3-pip \
    python3-venv \
    make \
    pkg-config \
    libssl-dev \
    libffi-dev \
    && rm -rf /var/lib/apt/lists/*

# Create working directory
WORKDIR /workspace

# Copy Python requirements and install
COPY tools/build_system/build.py /workspace/tools/build_system/
COPY tools/flash/flash_tool.py /workspace/tools/flash/

# Install Python dependencies
RUN pip3 install --no-cache-dir \
    pyserial \
    click \
    pyyaml \
    jinja2

# =============================================================================
# STM32 toolchain stage
# =============================================================================
FROM base AS stm32-toolchain

# Install STM32 specific tools
RUN apt-get update && apt-get install -y \
    gcc-arm-none-eabi \
    gdb-multiarch \
    openocd \
    && rm -rf /var/lib/apt/lists/*

# Download and install STM32CubeMX (optional, for advanced builds)
# RUN wget -q https://sw-center.st.com/packs/resource/library/stm32cube_mx_v6100-lin.zip \
#     && unzip -q stm32cube_mx_v6100-lin.zip \
#     && rm stm32cube_mx_v6100-lin.zip

# Set environment variables for STM32
ENV ARM_TOOLCHAIN_PATH=/usr/bin
ENV OPENOCD_PATH=/usr/share/openocd

# =============================================================================
# TI C2000 toolchain stage  
# =============================================================================
FROM base AS ti-c2000-toolchain

# Install TI C2000 specific dependencies
RUN apt-get update && apt-get install -y \
    libc6-i386 \
    lib32stdc++6 \
    lib32z1 \
    && rm -rf /var/lib/apt/lists/*

# Note: TI Code Composer Studio (CCS) or C2000Ware would typically be installed here
# For this example, we'll use a minimal setup with open-source alternatives
# In production, you would download and install the official TI toolchain

# Create placeholder for TI toolchain
RUN mkdir -p /opt/ti/ccs /opt/ti/c2000ware
ENV TI_TOOLCHAIN_PATH=/opt/ti/ccs
ENV C2000WARE_ROOT=/opt/ti/c2000ware

# =============================================================================
# Development stage - Full development environment
# =============================================================================
FROM base AS development

# Install both toolchains for development
RUN apt-get update && apt-get install -y \
    gcc-arm-none-eabi \
    gdb-multiarch \
    openocd \
    libc6-i386 \
    lib32stdc++6 \
    lib32z1 \
    vim \
    nano \
    htop \
    && rm -rf /var/lib/apt/lists/*

# Copy the entire project
COPY . /workspace/

# Set up build environment
ENV ARM_TOOLCHAIN_PATH=/usr/bin
ENV OPENOCD_PATH=/usr/share/openocd
ENV TI_TOOLCHAIN_PATH=/opt/ti/ccs
ENV C2000WARE_ROOT=/opt/ti/c2000ware

# Make build scripts executable
RUN chmod +x /workspace/tools/build_system/build.py
RUN chmod +x /workspace/tools/flash/flash_tool.py

# Set working directory to project root
WORKDIR /workspace

# Default command for development
CMD ["/bin/bash"]

# =============================================================================
# STM32 build stage
# =============================================================================
FROM stm32-toolchain AS stm32-build

# Copy project source
COPY . /workspace/

# Set build environment for STM32
ENV PLATFORM=stm32
ENV BUILD_TYPE=release

# Make build scripts executable
RUN chmod +x /workspace/tools/build_system/build.py

# Build STM32 examples
RUN cd /workspace && \
    python3 tools/build_system/build.py --platform STM32

# =============================================================================
# TI C2000 build stage
# =============================================================================
FROM ti-c2000-toolchain AS ti-c2000-build

# Copy project source
COPY . /workspace/

# Set build environment for TI C2000
ENV PLATFORM=ti_c2000
ENV BUILD_TYPE=release

# Make build scripts executable
RUN chmod +x /workspace/tools/build_system/build.py

# Build TI C2000 examples (when toolchain is available)
# RUN cd /workspace && \
#     python3 tools/build_system/build.py --platform ti_c2000 --examples

# =============================================================================
# Production stage - Minimal runtime image
# =============================================================================
FROM ubuntu:22.04 AS production

# Install minimal runtime dependencies
RUN apt-get update && apt-get install -y \
    python3 \
    python3-pip \
    && rm -rf /var/lib/apt/lists/*

# Install Python runtime dependencies
RUN pip3 install --no-cache-dir \
    pyserial \
    click

# Copy built artifacts and tools
COPY --from=stm32-build /workspace/build /workspace/build
COPY --from=stm32-build /workspace/tools /workspace/tools
COPY --from=stm32-build /workspace/docs /workspace/docs

# Set working directory
WORKDIR /workspace

# Expose common ports for debugging/flashing
EXPOSE 3333 4444

# Default command
CMD ["python3", "tools/flash/flash_tool.py", "--help"]

# =============================================================================
# Testing stage - For CI/CD testing
# =============================================================================
FROM development AS testing

# Install testing dependencies
RUN pip3 install --no-cache-dir \
    pytest \
    pytest-cov \
    cppcheck

# Copy test files (if they exist)
# COPY tests/ /workspace/tests/

# Run static analysis and tests
RUN cd /workspace && \
    find . -name "*.c" -o -name "*.h" | xargs cppcheck --error-exitcode=1 --enable=warning,style,performance,portability

# Default command for testing
CMD ["python3", "-m", "pytest", "-v"]
