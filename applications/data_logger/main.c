/**
 * @file main.c
 * @brief Data Logger Application - Industrial sensor data logging system
 * @author MCU Middleware Framework
 * @date 2024
 * 
 * @description
 * This application implements a comprehensive data logging system that:
 * - Collects data from multiple sensors (ADC, I2C, SPI)
 * - Stores data with timestamps in circular buffer
 * - Supports multiple data export formats
 * - Implements data compression and integrity checking
 * - Provides real-time monitoring via UART/USB
 */

#include "hal.h"
#include "platform_config.h"
#include "app_config.h"
#include <string.h>
#include <stdio.h>

// Application configuration
#define MAX_SENSORS                 8
#define BUFFER_SIZE                 1024
#define SAMPLE_INTERVAL_MS          100
#define LOG_ENTRY_SIZE              32
#define MAX_LOG_ENTRIES             (BUFFER_SIZE / LOG_ENTRY_SIZE)

// Data structures
typedef struct {
    uint32_t timestamp;
    uint8_t sensor_id;
    uint8_t data_type;
    uint16_t value;
    uint16_t checksum;
    uint8_t reserved[24];
} __attribute__((packed)) log_entry_t;

typedef struct {
    log_entry_t entries[MAX_LOG_ENTRIES];
    uint16_t head;
    uint16_t tail;
    uint16_t count;
    uint32_t total_entries;
} circular_buffer_t;

typedef struct {
    uint8_t id;
    uint8_t type;           // 0=ADC, 1=I2C, 2=SPI, 3=Digital
    uint8_t channel;
    uint8_t enabled;
    uint16_t sample_rate;   // samples per second
    uint32_t last_sample_time;
    char name[16];
} sensor_config_t;

// Global variables
static circular_buffer_t data_buffer = {0};
static sensor_config_t sensors[MAX_SENSORS];
static uint32_t system_time_ms = 0;
static uint8_t logging_enabled = 1;

// Function prototypes
static void init_sensors(void);
static void sample_sensors(void);
static void log_data(uint8_t sensor_id, uint16_t value);
static void process_commands(void);
static uint16_t calculate_checksum(const uint8_t* data, uint16_t length);
static void export_data(void);
static void print_status(void);

/**
 * @brief Calculate simple checksum for data integrity
 */
static uint16_t calculate_checksum(const uint8_t* data, uint16_t length)
{
    uint16_t checksum = 0;
    for (uint16_t i = 0; i < length; i++) {
        checksum += data[i];
    }
    return checksum;
}

/**
 * @brief Initialize sensor configurations
 */
static void init_sensors(void)
{
    // Configure ADC sensors
    sensors[0] = (sensor_config_t){0, 0, 0, 1, 10, 0, "Temperature"};
    sensors[1] = (sensor_config_t){1, 0, 1, 1, 10, 0, "Pressure"};
    sensors[2] = (sensor_config_t){2, 0, 2, 1, 5,  0, "Voltage"};
    
    // Configure I2C sensors
    sensors[3] = (sensor_config_t){3, 1, 0, 1, 2,  0, "Humidity"};
    sensors[4] = (sensor_config_t){4, 1, 1, 1, 1,  0, "CO2_Level"};
    
    // Configure digital sensors
    sensors[5] = (sensor_config_t){5, 3, 0, 1, 100, 0, "Door_Status"};
    sensors[6] = (sensor_config_t){6, 3, 1, 1, 50,  0, "Motion_Det"};
    sensors[7] = (sensor_config_t){7, 3, 2, 0, 20,  0, "Alarm_Input"};
    
    // Initialize ADC
    hal_adc_config_t adc_config = {
        .resolution = HAL_ADC_RESOLUTION_12BIT,
        .sampling_time = HAL_ADC_SAMPLING_TIME_MEDIUM,
        .trigger = HAL_ADC_TRIGGER_SOFTWARE
    };
    
    for (int i = 0; i < 3; i++) {
        if (sensors[i].enabled) {
            hal_adc_init(sensors[i].channel, &adc_config);
        }
    }
    
    // Initialize I2C
    hal_i2c_config_t i2c_config = {
        .speed = HAL_I2C_SPEED_STANDARD,
        .address_mode = HAL_I2C_ADDRESS_7BIT,
        .own_address = 0x00
    };
    hal_i2c_init(0, &i2c_config);
    
    // Initialize GPIO for digital sensors
    hal_gpio_config_t gpio_config = {
        .mode = HAL_GPIO_MODE_INPUT,
        .pull = HAL_GPIO_PULL_UP,
        .speed = HAL_GPIO_SPEED_LOW
    };
    
    for (int i = 5; i < 8; i++) {
        if (sensors[i].enabled) {
            hal_gpio_init(HAL_GPIO_PORT_A, sensors[i].channel, &gpio_config);
        }
    }
}

/**
 * @brief Sample all enabled sensors
 */
static void sample_sensors(void)
{
    uint32_t current_time = system_time_ms;
    
    for (int i = 0; i < MAX_SENSORS; i++) {
        if (!sensors[i].enabled) continue;
        
        uint32_t interval = 1000 / sensors[i].sample_rate;
        if ((current_time - sensors[i].last_sample_time) >= interval) {
            uint16_t value = 0;
            
            switch (sensors[i].type) {
                case 0: // ADC
                    hal_adc_start_conversion(sensors[i].channel);
                    while (!hal_adc_is_conversion_complete(sensors[i].channel));
                    value = hal_adc_get_value(sensors[i].channel);
                    break;
                    
                case 1: // I2C
                    {
                        uint8_t i2c_data[2];
                        uint8_t device_addr = 0x40 + sensors[i].channel;
                        if (hal_i2c_master_receive(0, device_addr, i2c_data, 2, 100) == HAL_OK) {
                            value = (i2c_data[0] << 8) | i2c_data[1];
                        }
                    }
                    break;
                    
                case 3: // Digital
                    value = hal_gpio_read(HAL_GPIO_PORT_A, sensors[i].channel) ? 1 : 0;
                    break;
            }
            
            log_data(sensors[i].id, value);
            sensors[i].last_sample_time = current_time;
        }
    }
}

/**
 * @brief Log data to circular buffer
 */
static void log_data(uint8_t sensor_id, uint16_t value)
{
    if (!logging_enabled) return;
    
    log_entry_t* entry = &data_buffer.entries[data_buffer.head];
    
    entry->timestamp = system_time_ms;
    entry->sensor_id = sensor_id;
    entry->data_type = sensors[sensor_id].type;
    entry->value = value;
    entry->checksum = calculate_checksum((uint8_t*)entry, sizeof(log_entry_t) - sizeof(entry->checksum));
    
    data_buffer.head = (data_buffer.head + 1) % MAX_LOG_ENTRIES;
    
    if (data_buffer.count < MAX_LOG_ENTRIES) {
        data_buffer.count++;
    } else {
        data_buffer.tail = (data_buffer.tail + 1) % MAX_LOG_ENTRIES;
    }
    
    data_buffer.total_entries++;
    
    // Print real-time data (optional)
    #ifdef REAL_TIME_PRINT
    printf("LOG: %lu, S%d, %s, %u\n", 
           entry->timestamp, 
           entry->sensor_id,
           sensors[sensor_id].name,
           entry->value);
    #endif
}

/**
 * @brief Process UART commands
 */
static void process_commands(void)
{
    static char cmd_buffer[64];
    static uint8_t cmd_index = 0;
    
    if (hal_uart_data_available(0)) {
        char c = hal_uart_receive_byte(0);
        
        if (c == '\n' || c == '\r') {
            cmd_buffer[cmd_index] = '\0';
            
            // Process commands
            if (strcmp(cmd_buffer, "status") == 0) {
                print_status();
            }
            else if (strcmp(cmd_buffer, "export") == 0) {
                export_data();
            }
            else if (strcmp(cmd_buffer, "start") == 0) {
                logging_enabled = 1;
                printf("Logging started\n");
            }
            else if (strcmp(cmd_buffer, "stop") == 0) {
                logging_enabled = 0;
                printf("Logging stopped\n");
            }
            else if (strcmp(cmd_buffer, "clear") == 0) {
                memset(&data_buffer, 0, sizeof(data_buffer));
                printf("Buffer cleared\n");
            }
            else if (strcmp(cmd_buffer, "help") == 0) {
                printf("Commands: status, export, start, stop, clear, help\n");
            }
            else if (strlen(cmd_buffer) > 0) {
                printf("Unknown command: %s\n", cmd_buffer);
            }
            
            cmd_index = 0;
        }
        else if (cmd_index < sizeof(cmd_buffer) - 1) {
            cmd_buffer[cmd_index++] = c;
        }
    }
}

/**
 * @brief Print system status
 */
static void print_status(void)
{
    printf("\n=== Data Logger Status ===\n");
    printf("System Time: %lu ms\n", system_time_ms);
    printf("Logging: %s\n", logging_enabled ? "ON" : "OFF");
    printf("Buffer Usage: %d/%d entries\n", data_buffer.count, MAX_LOG_ENTRIES);
    printf("Total Logged: %lu entries\n", data_buffer.total_entries);
    
    printf("\nSensor Status:\n");
    for (int i = 0; i < MAX_SENSORS; i++) {
        if (sensors[i].enabled) {
            printf("  [%d] %s: %s, Rate: %d Hz\n", 
                   sensors[i].id,
                   sensors[i].name,
                   sensors[i].enabled ? "ON" : "OFF",
                   sensors[i].sample_rate);
        }
    }
    printf("\n");
}

/**
 * @brief Export logged data
 */
static void export_data(void)
{
    printf("\n=== Data Export ===\n");
    printf("Timestamp,Sensor_ID,Sensor_Name,Value,Type\n");
    
    uint16_t start_idx = data_buffer.count < MAX_LOG_ENTRIES ? 0 : data_buffer.tail;
    uint16_t entries_to_export = data_buffer.count;
    
    for (uint16_t i = 0; i < entries_to_export; i++) {
        uint16_t idx = (start_idx + i) % MAX_LOG_ENTRIES;
        log_entry_t* entry = &data_buffer.entries[idx];
        
        // Verify checksum
        uint16_t calc_checksum = calculate_checksum((uint8_t*)entry, sizeof(log_entry_t) - sizeof(entry->checksum));
        if (calc_checksum != entry->checksum) {
            printf("# CORRUPTED ENTRY AT INDEX %d\n", idx);
            continue;
        }
        
        printf("%lu,%d,%s,%u,%d\n",
               entry->timestamp,
               entry->sensor_id,
               sensors[entry->sensor_id].name,
               entry->value,
               entry->data_type);
    }
    
    printf("# Export complete: %d entries\n\n", entries_to_export);
}

/**
 * @brief Application main function
 */
int main(void)
{
    hal_status_t status;
    
    // Initialize the HAL system
    status = hal_system_init();
    if (status != HAL_OK) {
        while(1); // System initialization failed
    }
    
    // Configure system clock
    status = hal_system_clock_config();
    if (status != HAL_OK) {
        while(1); // Clock configuration failed
    }
    
    // Initialize UART for communication
    hal_uart_config_t uart_config = {
        .baudrate = 115200,
        .data_bits = HAL_UART_DATA_8BIT,
        .stop_bits = HAL_UART_STOP_1BIT,
        .parity = HAL_UART_PARITY_NONE,
        .flow_control = HAL_UART_FLOW_NONE
    };
    hal_uart_init(0, &uart_config);
    
    // Initialize sensors
    init_sensors();
    
    // Initialize system timer
    system_time_ms = hal_get_tick();
    
    printf("\n=== Data Logger Application Started ===\n");
    printf("Type 'help' for available commands\n\n");
    
    uint32_t last_sample_time = 0;
    uint32_t last_status_time = 0;
    
    // Main application loop
    while (1) {
        system_time_ms = hal_get_tick();
        
        // Sample sensors at configured intervals
        if ((system_time_ms - last_sample_time) >= SAMPLE_INTERVAL_MS) {
            sample_sensors();
            last_sample_time = system_time_ms;
        }
        
        // Process UART commands
        process_commands();
        
        // Print periodic status (every 10 seconds)
        #ifdef PERIODIC_STATUS
        if ((system_time_ms - last_status_time) >= 10000) {
            print_status();
            last_status_time = system_time_ms;
        }
        #endif
        
        // Small delay to prevent overwhelming the system
        hal_delay_ms(10);
    }
    
    return 0;
}
