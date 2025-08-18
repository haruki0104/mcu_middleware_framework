#!/bin/bash

# MCU Middleware Framework Docker Setup Script
# This script helps set up the Docker development environment

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

# Default values
PLATFORM=""
BUILD_TYPE="Debug"
TARGET_MCU=""
CLEAN_BUILD=false
INTERACTIVE=false
PULL_IMAGES=false

# Function to print colored output
print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Function to show usage
show_usage() {
    cat << EOF
MCU Middleware Framework Docker Setup Script

Usage: $0 [OPTIONS] COMMAND

Commands:
    setup           Initial setup of Docker environment
    build           Build Docker images
    dev             Start development environment
    build-fw        Build firmware for specified platform
    test            Run tests
    clean           Clean up Docker resources
    help            Show this help message

Options:
    -p, --platform PLATFORM    Target platform (stm32, ti_c2000)
    -m, --mcu MCU              Target MCU (STM32G474xx, F28P55x, etc.)
    -t, --type TYPE            Build type (Debug, Release) [default: Debug]
    -c, --clean                Clean build before starting
    -i, --interactive          Run in interactive mode
    --pull                     Pull latest images before building
    -h, --help                 Show this help message

Examples:
    $0 setup                                    # Initial setup
    $0 dev                                      # Start development environment
    $0 build-fw -p stm32 -m STM32G474xx        # Build STM32 firmware
    $0 build-fw -p ti_c2000 -m F28P55x -t Release  # Build TI C2000 release
    $0 test                                     # Run all tests
    $0 clean                                    # Clean up everything

EOF
}

# Function to check prerequisites
check_prerequisites() {
    print_info "Checking prerequisites..."
    
    # Check if Docker is installed and running
    if ! command -v docker &> /dev/null; then
        print_error "Docker is not installed. Please install Docker first."
        exit 1
    fi
    
    if ! docker info &> /dev/null; then
        print_error "Docker is not running. Please start Docker first."
        exit 1
    fi
    
    # Check if Docker Compose is available
    if ! command -v docker-compose &> /dev/null && ! docker compose version &> /dev/null; then
        print_error "Docker Compose is not available. Please install Docker Compose."
        exit 1
    fi
    
    # Determine compose command
    if docker compose version &> /dev/null; then
        COMPOSE_CMD="docker compose"
    else
        COMPOSE_CMD="docker-compose"
    fi
    
    print_success "Prerequisites check passed"
}

# Function to setup environment
setup_environment() {
    print_info "Setting up MCU Middleware Framework Docker environment..."
    
    cd "$PROJECT_ROOT"
    
    # Create necessary directories
    mkdir -p build
    mkdir -p test-reports
    mkdir -p docs-output
    
    # Create .env file if it doesn't exist
    if [ ! -f ".env" ]; then
        cat > .env << EOF
# MCU Middleware Framework Environment Configuration

# User settings
USER_ID=$(id -u)
GROUP_ID=$(id -g)

# Default build settings
PLATFORM=stm32
BUILD_TYPE=Debug
TARGET_MCU=STM32G474xx

# Docker settings
COMPOSE_PROJECT_NAME=mcu_middleware
DOCKER_BUILDKIT=1
BUILDKIT_PROGRESS=plain

# Toolchain paths (customize as needed)
# TI_C2000_TOOLCHAIN_PATH=/opt/ti/ccs/tools/compiler/ti-cgt-c2000
# C2000WARE_PATH=/opt/ti/c2000/C2000Ware
# ARM_TOOLCHAIN_PATH=/usr/bin
# STM32CUBE_HAL_PATH=/opt/STM32Cube/Repository/STM32Cube_FW_G4_V1.5.0
EOF
        print_success "Created .env file"
    else
        print_info ".env file already exists"
    fi
    
    # Create docker-compose.override.yml if it doesn't exist
    if [ ! -f "docker-compose.override.yml" ]; then
        cp docker-compose.override.yml.example docker-compose.override.yml 2>/dev/null || true
        print_info "You can customize docker-compose.override.yml for your local environment"
    fi
    
    print_success "Environment setup completed"
}

# Function to build Docker images
build_images() {
    print_info "Building Docker images..."
    
    cd "$PROJECT_ROOT"
    
    if [ "$PULL_IMAGES" = true ]; then
        print_info "Pulling base images..."
        $COMPOSE_CMD pull
    fi
    
    # Build all images
    print_info "Building development image..."
    $COMPOSE_CMD build mcu-dev
    
    print_info "Building STM32 builder image..."
    $COMPOSE_CMD build stm32-builder
    
    print_info "Building TI C2000 builder image..."
    $COMPOSE_CMD build ti-c2000-builder
    
    print_info "Building testing image..."
    $COMPOSE_CMD build tester
    
    print_success "All images built successfully"
}

# Function to start development environment
start_dev_environment() {
    print_info "Starting development environment..."
    
    cd "$PROJECT_ROOT"
    
    if [ "$INTERACTIVE" = true ]; then
        print_info "Starting interactive development container..."
        $COMPOSE_CMD run --rm mcu-dev bash
    else
        print_info "Starting development services..."
        $COMPOSE_CMD up -d mcu-dev docs
        
        print_success "Development environment started"
        print_info "Access development container: docker exec -it mcu-dev-container bash"
        print_info "Access documentation: http://localhost:8000"
    fi
}

# Function to build firmware
build_firmware() {
    if [ -z "$PLATFORM" ]; then
        print_error "Platform not specified. Use -p or --platform option."
        exit 1
    fi
    
    print_info "Building firmware for platform: $PLATFORM"
    
    cd "$PROJECT_ROOT"
    
    # Set environment variables
    export PLATFORM
    export BUILD_TYPE
    export TARGET_MCU
    
    if [ "$CLEAN_BUILD" = true ]; then
        print_info "Cleaning previous build..."
        rm -rf build/${PLATFORM}_${TARGET_MCU}_${BUILD_TYPE}
    fi
    
    case "$PLATFORM" in
        stm32)
            print_info "Building STM32 firmware..."
            $COMPOSE_CMD up stm32-builder
            ;;
        ti_c2000)
            print_info "Building TI C2000 firmware..."
            $COMPOSE_CMD up ti-c2000-builder
            ;;
        all)
            print_info "Building for all platforms..."
            $COMPOSE_CMD up multi-builder
            ;;
        *)
            print_error "Unsupported platform: $PLATFORM"
            print_info "Supported platforms: stm32, ti_c2000, all"
            exit 1
            ;;
    esac
    
    print_success "Firmware build completed"
    
    # Show build artifacts
    if [ -d "build" ]; then
        print_info "Build artifacts:"
        find build/ -name "*.hex" -o -name "*.bin" -o -name "*.out" | sort
    fi
}

# Function to run tests
run_tests() {
    print_info "Running tests..."
    
    cd "$PROJECT_ROOT"
    
    $COMPOSE_CMD up tester
    
    print_success "Tests completed"
    
    # Show test reports
    if [ -d "test-reports" ]; then
        print_info "Test reports available in test-reports/"
        ls -la test-reports/
    fi
}

# Function to clean up Docker resources
cleanup() {
    print_info "Cleaning up Docker resources..."
    
    cd "$PROJECT_ROOT"
    
    # Stop and remove containers
    $COMPOSE_CMD down -v
    
    # Remove images
    print_info "Removing Docker images..."
    docker images | grep mcu-middleware | awk '{print $3}' | xargs -r docker rmi -f
    
    # Clean build artifacts
    print_info "Cleaning build artifacts..."
    rm -rf build/*
    rm -rf test-reports/*
    rm -rf docs-output/*
    
    # Prune Docker system
    docker system prune -f
    
    print_success "Cleanup completed"
}

# Function to show status
show_status() {
    print_info "MCU Middleware Framework Docker Status"
    echo "======================================"
    
    cd "$PROJECT_ROOT"
    
    # Show running containers
    echo
    print_info "Running containers:"
    $COMPOSE_CMD ps
    
    # Show Docker images
    echo
    print_info "Available images:"
    docker images | grep -E "(mcu-middleware|REPOSITORY)"
    
    # Show volumes
    echo
    print_info "Docker volumes:"
    docker volume ls | grep mcu
    
    # Show build artifacts
    echo
    print_info "Build artifacts:"
    if [ -d "build" ]; then
        find build/ -type f \( -name "*.hex" -o -name "*.bin" -o -name "*.out" \) | head -10
    else
        echo "No build artifacts found"
    fi
}

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -p|--platform)
            PLATFORM="$2"
            shift 2
            ;;
        -m|--mcu)
            TARGET_MCU="$2"
            shift 2
            ;;
        -t|--type)
            BUILD_TYPE="$2"
            shift 2
            ;;
        -c|--clean)
            CLEAN_BUILD=true
            shift
            ;;
        -i|--interactive)
            INTERACTIVE=true
            shift
            ;;
        --pull)
            PULL_IMAGES=true
            shift
            ;;
        -h|--help)
            show_usage
            exit 0
            ;;
        setup|build|dev|build-fw|test|clean|status|help)
            COMMAND="$1"
            shift
            ;;
        *)
            print_error "Unknown option: $1"
            show_usage
            exit 1
            ;;
    esac
done

# Set default MCU based on platform
if [ -n "$PLATFORM" ] && [ -z "$TARGET_MCU" ]; then
    case "$PLATFORM" in
        stm32)
            TARGET_MCU="STM32G474xx"
            ;;
        ti_c2000)
            TARGET_MCU="F28P55x"
            ;;
    esac
fi

# Check if command is provided
if [ -z "$COMMAND" ]; then
    print_error "No command specified"
    show_usage
    exit 1
fi

# Check prerequisites
check_prerequisites

# Execute command
case "$COMMAND" in
    setup)
        setup_environment
        ;;
    build)
        build_images
        ;;
    dev)
        start_dev_environment
        ;;
    build-fw)
        build_firmware
        ;;
    test)
        run_tests
        ;;
    clean)
        cleanup
        ;;
    status)
        show_status
        ;;
    help)
        show_usage
        ;;
    *)
        print_error "Unknown command: $COMMAND"
        show_usage
        exit 1
        ;;
esac

print_success "Operation completed successfully!"
