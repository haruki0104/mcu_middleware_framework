# Data Logger Application

## Overview

Industrial-grade data logging system that collects, stores, and exports sensor data with high reliability and real-time monitoring capabilities.

## Features

- **Multi-sensor Support**: ADC, I2C, SPI, and digital sensors
- **Circular Buffer**: Efficient memory usage with configurable buffer size
- **Data Integrity**: Checksum validation for logged entries
- **Real-time Monitoring**: UART command interface
- **Export Capabilities**: CSV format data export
- **Configurable Sampling**: Per-sensor sampling rates
- **Error Recovery**: Automatic sensor error detection and recovery

## Hardware Requirements

### STM32 Platform
- **MCU**: STM32G474 or compatible
- **RAM**: Minimum 8KB for buffer operations
- **Flash**: Minimum 32KB for application code
- **Peripherals**: ADC, I2C, UART, GPIO

### TI C2000 Platform
- **MCU**: F28P55x or compatible
- **RAM**: Minimum 8KB for buffer operations
- **Flash**: Minimum 32KB for application code
- **Peripherals**: ADC, I2C, SCI, GPIO

## Sensor Configuration

### Supported Sensor Types

1. **ADC Sensors** (Analog)
   - Temperature sensors (thermistors, RTDs)
   - Pressure transducers
   - Voltage/current monitoring

2. **I2C Sensors** (Digital)
   - Environmental sensors (humidity, CO2)
   - IMU/accelerometers
   - Digital temperature sensors

3. **Digital Sensors** (GPIO)
   - Door/window status
   - Motion detectors
   - Alarm inputs

### Default Sensor Setup

| ID | Name        | Type | Channel | Rate (Hz) | Description        |
|----|-------------|------|---------|-----------|-------------------|
| 0  | Temperature | ADC  | 0       | 10        | Ambient temperature|
| 1  | Pressure    | ADC  | 1       | 10        | System pressure    |
| 2  | Voltage     | ADC  | 2       | 5         | Supply voltage     |
| 3  | Humidity    | I2C  | 0       | 2         | Relative humidity  |
| 4  | CO2_Level   | I2C  | 1       | 1         | CO2 concentration  |
| 5  | Door_Status | GPIO | 0       | 100       | Door open/closed   |
| 6  | Motion_Det  | GPIO | 1       | 50        | Motion detection   |
| 7  | Alarm_Input | GPIO | 2       | 20        | External alarm     |

## UART Commands

Connect via UART (115200 baud, 8N1) and use these commands:

- `status` - Display system and sensor status
- `export` - Export all logged data in CSV format
- `start` - Start data logging
- `stop` - Stop data logging
- `clear` - Clear data buffer
- `help` - Show available commands

## Configuration Options

Edit `app_config.h` to customize:

```c
#define DATA_LOGGER_BUFFER_SIZE         1024    // Buffer size in bytes
#define DATA_LOGGER_MAX_SENSORS         8       // Maximum sensors
#define DATA_LOGGER_SAMPLE_RATE_HZ      10      // Default sample rate
#define ENABLE_REAL_TIME_PRINT          1       // Real-time data output
#define ENABLE_CHECKSUM_VALIDATION      1       // Data integrity checks
```

## Building the Application

### Using Make directly
```bash
cd tools/build_system
make TARGET_PLATFORM=STM32 TARGET_MCU=STM32G474xx -f makefiles/applications.mk data_logger
```

### Using Docker
```bash
./scripts/docker-setup.sh build-fw -p stm32 -m STM32G474xx
# Application will be built automatically with examples
```

### Using Python build script
```bash
python3 tools/build_system/build.py --platform STM32 --mcu STM32G474xx --applications
```

## Deployment

### Flash to Target
```bash
# Using make
make TARGET_PLATFORM=STM32 -f makefiles/applications.mk flash_data_logger

# Using Python script
python3 tools/flash/flash_tool.py --platform STM32 --mcu STM32G474xx --firmware build/STM32_STM32G474xx_Release/applications/data_logger.elf
```

### Debug Session
```bash
make TARGET_PLATFORM=STM32 -f makefiles/applications.mk debug_data_logger
```

## Usage Example

1. **Connect Hardware**
   - Connect sensors to configured ADC channels
   - Connect I2C sensors to I2C bus
   - Connect digital sensors to GPIO pins
   - Connect UART for monitoring

2. **Start Application**
   - Flash the application to target MCU
   - Open UART terminal (115200 baud)
   - Application starts automatically

3. **Monitor Data**
   ```
   === Data Logger Application Started ===
   Type 'help' for available commands
   
   > status
   === Data Logger Status ===
   System Time: 15420 ms
   Logging: ON
   Buffer Usage: 154/32 entries
   Total Logged: 154 entries
   
   Sensor Status:
     [0] Temperature: ON, Rate: 10 Hz
     [1] Pressure: ON, Rate: 10 Hz
     [2] Voltage: ON, Rate: 5 Hz
   ```

4. **Export Data**
   ```
   > export
   === Data Export ===
   Timestamp,Sensor_ID,Sensor_Name,Value,Type
   1000,0,Temperature,2456,0
   1100,0,Temperature,2458,0
   1100,1,Pressure,1024,0
   ```

## Performance Characteristics

- **Memory Usage**: ~2KB RAM + buffer size
- **CPU Usage**: <5% at 10Hz sampling rate
- **Maximum Logging Rate**: 1000 samples/second
- **Buffer Efficiency**: 32 bytes per log entry
- **Data Integrity**: CRC16 checksum validation

## Customization

### Adding New Sensors

1. **Update sensor configuration** in `init_sensors()`:
   ```c
   sensors[8] = (sensor_config_t){8, 0, 3, 1, 5, 0, "New_Sensor"};
   ```

2. **Add sensor reading logic** in `sample_sensors()`:
   ```c
   case 4: // New sensor type
       value = read_new_sensor(sensors[i].channel);
       break;
   ```

3. **Update MAX_SENSORS** in `app_config.h`

### Modifying Data Format

Edit the `log_entry_t` structure to change data format:
```c
typedef struct {
    uint32_t timestamp;
    uint8_t sensor_id;
    float value;          // Changed to float
    uint8_t quality;      // Added quality indicator
    // ... other fields
} log_entry_t;
```

## Troubleshooting

### Common Issues

1. **Buffer Overflow**
   - Increase `DATA_LOGGER_BUFFER_SIZE`
   - Reduce sensor sampling rates
   - Implement data export automation

2. **Sensor Read Errors**
   - Check hardware connections
   - Verify I2C device addresses
   - Enable debug logging

3. **UART Communication Issues**
   - Verify baud rate settings
   - Check UART pin configuration
   - Test with simple terminal program

### Debug Features

Enable debug mode by defining `DEBUG` in build configuration:
- Verbose sensor status
- Error condition reporting
- Memory usage statistics
- Performance profiling

## Integration with Other Applications

The data logger can be integrated with other applications:
- **Communication Gateway**: Send data via Ethernet/WiFi
- **Industrial HMI**: Display real-time sensor values
- **Motor Controller**: Log control parameters and feedback

## License

This application is part of the MCU Middleware Framework and follows the project's licensing terms.
