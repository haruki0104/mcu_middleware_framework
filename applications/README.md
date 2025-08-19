# MCU Middleware Framework Applications

This directory contains real-world applications built using the MCU Middleware Framework. These applications demonstrate practical implementations for industrial and commercial use cases.

## Available Applications

### 1. Data Logger (`data_logger/`)
**Industrial sensor data logging system**
- Multi-sensor data collection (ADC, I2C, SPI, GPIO)
- Circular buffer with data integrity checking
- Real-time monitoring and CSV export
- Configurable sampling rates per sensor
- UART command interface

**Use Cases:**
- Environmental monitoring systems
- Industrial process monitoring
- Quality control data collection
- Equipment performance logging

### 2. Communication Gateway (`communication_gateway/`)
**Multi-protocol communication hub**
- Protocol bridging (UART ↔ SPI ↔ I2C ↔ Ethernet)
- Message routing and queuing
- Real-time protocol translation
- Connection management and monitoring
- Configurable routing rules

**Use Cases:**
- Industrial IoT gateways
- Legacy system integration
- Protocol conversion systems
- Remote monitoring hubs

### 3. Motor Controller (`motor_controller/`)
**Advanced motor control application**
- PWM-based speed control
- PID control algorithms
- Safety interlocks and protection
- Real-time feedback monitoring
- Remote control interface

**Use Cases:**
- Industrial automation
- Robotics applications
- HVAC systems
- Conveyor control systems

### 4. Sensor Monitor (`sensor_monitor/`)
**Comprehensive sensor monitoring system**
- Multi-sensor data acquisition
- Threshold monitoring and alerts
- Data visualization support
- Calibration management
- Historical data analysis

**Use Cases:**
- Building automation
- Environmental monitoring
- Safety monitoring systems
- Research data collection

## Building Applications

### Prerequisites
- MCU Middleware Framework properly configured
- Target platform toolchain installed
- Docker environment (optional)

### Build All Applications
```bash
# Using Python build script
python3 tools/build_system/build.py --platform STM32 --mcu STM32G474xx --applications

# Using Make directly
cd tools/build_system
make TARGET_PLATFORM=STM32 TARGET_MCU=STM32G474xx applications

# Using Docker
./scripts/docker-setup.sh build-fw -p stm32 -m STM32G474xx
```

### Build Specific Application
```bash
# Using Python build script
python3 tools/build_system/build.py --platform STM32 --mcu STM32G474xx --app-name data_logger

# Using Make directly
cd tools/build_system
make TARGET_PLATFORM=STM32 -f makefiles/applications.mk data_logger

# Using Docker with environment variable
BUILD_APPS=data_logger ./scripts/docker-setup.sh build-fw -p stm32
```

### Build with Configuration
```bash
# Build application with specific configuration
make TARGET_PLATFORM=STM32 -f makefiles/applications.mk motor_controller_advanced
make TARGET_PLATFORM=STM32 -f makefiles/applications.mk sensor_monitor_industrial
```

## Application Structure

Each application follows a standardized structure:

```
application_name/
├── main.c              # Main application code
├── app_config.h        # Application-specific configuration
├── README.md           # Application documentation
├── configs/            # Configuration variants (optional)
│   ├── basic/
│   └── advanced/
├── tests/              # Unit tests (optional)
│   └── test_main.c
└── docs/               # Additional documentation (optional)
    ├── user_manual.md
    └── api_reference.md
```

## Configuration Management

Applications support multiple configuration variants:

### Basic Configuration
- Minimal feature set
- Lower resource usage
- Simplified operation

### Advanced Configuration  
- Full feature set
- Enhanced capabilities
- More resource requirements

### Industrial Configuration
- Robust error handling
- Extended monitoring
- Compliance features

## Deployment Options

### 1. Direct Flash
```bash
# Flash specific application
make TARGET_PLATFORM=STM32 -f makefiles/applications.mk flash_data_logger

# Using Python flash tool
python3 tools/flash/flash_tool.py --platform STM32 --mcu STM32G474xx \
  --firmware build/STM32_STM32G474xx_Release/applications/data_logger.elf
```

### 2. Docker Deployment
```bash
# Build and run in container
docker-compose up mcu-dev
docker exec -it mcu-dev-container bash
# Inside container: flash application to connected hardware
```

### 3. Package for Distribution
```bash
# Create distribution packages
make TARGET_PLATFORM=STM32 -f makefiles/applications.mk package_applications

# Packages created in build/packages/
ls build/packages/
# data_logger-STM32-STM32G474xx.tar.gz
# communication_gateway-STM32-STM32G474xx.tar.gz
```

## Debugging Applications

### Using GDB with OpenOCD (STM32)
```bash
# Start debug session
make TARGET_PLATFORM=STM32 -f makefiles/applications.mk debug_data_logger

# Or manually:
openocd -f interface/stlink.cfg -f target/stm32g4x.cfg &
arm-none-eabi-gdb build/STM32_STM32G474xx_Debug/applications/data_logger.elf
```

### Using Code Composer Studio (TI C2000)
```bash
# Load application in CCS
make TARGET_PLATFORM=TI_C2000 -f makefiles/applications.mk ti_c2000_builder
# Then load .out file in Code Composer Studio
```

## Testing Applications

### Unit Tests
```bash
# Run application unit tests
make TARGET_PLATFORM=STM32 -f makefiles/applications.mk test_applications
```

### Integration Tests
```bash
# Test with hardware in the loop
python3 tests/integration/test_applications.py --platform STM32 --hardware-connected
```

## Application Management Commands

### List Available Applications
```bash
make -f makefiles/applications.mk list_applications
```

### Application Information
```bash
make -f makefiles/applications.mk app_info_data_logger
make -f makefiles/applications.mk app_info_communication_gateway
```

### Clean Applications
```bash
# Clean all applications
make -f makefiles/applications.mk clean_applications

# Clean specific application
make -f makefiles/applications.mk clean_data_logger
```

## Performance Characteristics

| Application | RAM Usage | Flash Usage | CPU Usage | Max Sample Rate |
|-------------|-----------|-------------|-----------|----------------|
| Data Logger | ~4KB | ~24KB | <5% | 1000 Hz |
| Comm Gateway | ~6KB | ~32KB | <10% | 100 msg/sec |
| Motor Controller | ~2KB | ~16KB | <15% | 10 kHz PWM |
| Sensor Monitor | ~3KB | ~20KB | <8% | 500 Hz |

## Creating New Applications

### 1. Application Template
```bash
# Create new application directory
mkdir applications/my_new_app
cd applications/my_new_app

# Copy template files
cp ../data_logger/app_config.h ./
cp ../data_logger/main.c ./
```

### 2. Customize Configuration
Edit `app_config.h` with your specific requirements:
```c
#define APP_VERSION_STRING      "1.0.0"
#define MY_APP_SPECIFIC_CONFIG  1
// Add your configuration parameters
```

### 3. Implement Application Logic
Edit `main.c` with your application code:
```c
int main(void) {
    // Initialize HAL
    hal_system_init();
    hal_system_clock_config();
    
    // Your application initialization
    init_my_application();
    
    // Main loop
    while (1) {
        process_my_application();
        hal_delay_ms(10);
    }
}
```

### 4. Update Build System
The build system automatically discovers new applications in the `applications/` directory. No manual configuration needed.

### 5. Test and Document
- Create unit tests in `tests/`
- Write comprehensive `README.md`
- Add configuration examples

## Integration Examples

### Combining Applications
Applications can work together through shared interfaces:

```c
// In communication_gateway/main.c
extern void data_logger_send_data(const uint8_t* data, uint16_t length);

// In data_logger/main.c  
void data_logger_send_data(const uint8_t* data, uint16_t length) {
    // Send data via communication gateway
}
```

### Shared Libraries
Create shared functionality in `core/` directory:
```c
// core/app_common.h
typedef struct {
    uint32_t timestamp;
    uint8_t data[64];
} shared_message_t;

void process_shared_message(const shared_message_t* msg);
```

## Best Practices

### Code Organization
- Keep application-specific code in application directories
- Use HAL abstraction for all hardware access
- Implement proper error handling
- Follow consistent naming conventions

### Resource Management
- Monitor RAM and Flash usage
- Implement proper cleanup
- Use circular buffers for data storage
- Optimize for target platform

### Documentation
- Maintain comprehensive README files
- Document configuration options
- Provide usage examples
- Include troubleshooting guides

### Testing
- Write unit tests for critical functions
- Test on actual hardware
- Validate with different configurations
- Performance testing under load

## Support and Contributing

For questions, issues, or contributions:
1. Check application-specific README files
2. Review the main project documentation
3. Submit issues via the project's issue tracker
4. Follow the project's contribution guidelines

## License

All applications are part of the MCU Middleware Framework and follow the project's licensing terms.
