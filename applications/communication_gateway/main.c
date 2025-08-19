/**
 * @file main.c
 * @brief Communication Gateway Application - Multi-protocol communication hub
 * @author MCU Middleware Framework
 * @date 2024
 * 
 * @description
 * This application implements a communication gateway that:
 * - Bridges multiple communication protocols (UART, SPI, I2C, Ethernet)
 * - Provides protocol translation and data routing
 * - Implements message queuing and buffering
 * - Supports remote monitoring and configuration
 * - Handles multiple concurrent connections
 */

#include "hal.h"
#include "platform_config.h"
#include "app_config.h"
#include <string.h>
#include <stdio.h>

// Protocol definitions
#define PROTOCOL_UART           0
#define PROTOCOL_SPI            1
#define PROTOCOL_I2C            2
#define PROTOCOL_ETHERNET       3
#define PROTOCOL_CAN            4

// Message types
#define MSG_TYPE_DATA           0x01
#define MSG_TYPE_COMMAND        0x02
#define MSG_TYPE_RESPONSE       0x03
#define MSG_TYPE_STATUS         0x04
#define MSG_TYPE_ERROR          0x05

// Gateway configuration
#define MAX_CONNECTIONS         8
#define MAX_MESSAGE_SIZE        256
#define MESSAGE_QUEUE_SIZE      32
#define ROUTING_TABLE_SIZE      16

// Data structures
typedef struct {
    uint8_t protocol;
    uint8_t channel;
    uint8_t device_id;
    uint32_t address;
    uint8_t status;
    uint32_t last_activity;
    char name[16];
} connection_t;

typedef struct {
    uint8_t type;
    uint8_t source_protocol;
    uint8_t source_channel;
    uint8_t dest_protocol;
    uint8_t dest_channel;
    uint16_t length;
    uint8_t data[MAX_MESSAGE_SIZE];
    uint32_t timestamp;
    uint16_t sequence;
} message_t;

typedef struct {
    message_t messages[MESSAGE_QUEUE_SIZE];
    uint16_t head;
    uint16_t tail;
    uint16_t count;
} message_queue_t;

typedef struct {
    uint8_t source_protocol;
    uint8_t source_channel;
    uint8_t dest_protocol;
    uint8_t dest_channel;
    uint8_t enabled;
    uint8_t bidirectional;
} route_entry_t;

// Global variables
static connection_t connections[MAX_CONNECTIONS];
static message_queue_t message_queue = {0};
static route_entry_t routing_table[ROUTING_TABLE_SIZE];
static uint32_t system_time_ms = 0;
static uint16_t message_sequence = 0;
static uint32_t total_messages_processed = 0;

// Function prototypes
static void init_connections(void);
static void init_routing_table(void);
static void process_messages(void);
static void route_message(message_t* msg);
static uint8_t enqueue_message(const message_t* msg);
static uint8_t dequeue_message(message_t* msg);
static void handle_uart_data(uint8_t channel);
static void handle_spi_data(uint8_t channel);
static void handle_i2c_data(uint8_t channel);
static void send_message(const message_t* msg);
static void process_commands(void);
static void print_status(void);
static void print_connections(void);
static void print_routing_table(void);

/**
 * @brief Initialize communication connections
 */
static void init_connections(void)
{
    // Initialize all connections as inactive
    memset(connections, 0, sizeof(connections));
    
    // Configure UART connections
    connections[0] = (connection_t){PROTOCOL_UART, 0, 0x01, 0, 1, 0, "UART0_Device"};
    connections[1] = (connection_t){PROTOCOL_UART, 1, 0x02, 0, 1, 0, "UART1_Device"};
    
    // Configure SPI connections
    connections[2] = (connection_t){PROTOCOL_SPI, 0, 0x10, 0, 1, 0, "SPI0_Sensor"};
    connections[3] = (connection_t){PROTOCOL_SPI, 1, 0x11, 0, 1, 0, "SPI1_Display"};
    
    // Configure I2C connections
    connections[4] = (connection_t){PROTOCOL_I2C, 0, 0x48, 0x48, 1, 0, "I2C_TempSensor"};
    connections[5] = (connection_t){PROTOCOL_I2C, 0, 0x50, 0x50, 1, 0, "I2C_EEPROM"};
    
    // Configure Ethernet connections (if available)
    #ifdef ENABLE_ETHERNET
    connections[6] = (connection_t){PROTOCOL_ETHERNET, 0, 0x01, 0xC0A80101, 1, 0, "ETH_Server"};
    connections[7] = (connection_t){PROTOCOL_ETHERNET, 1, 0x02, 0xC0A80102, 1, 0, "ETH_Client"};
    #endif
    
    // Initialize UART
    hal_uart_config_t uart_config = {
        .baudrate = 115200,
        .data_bits = HAL_UART_DATA_8BIT,
        .stop_bits = HAL_UART_STOP_1BIT,
        .parity = HAL_UART_PARITY_NONE,
        .flow_control = HAL_UART_FLOW_NONE
    };
    
    hal_uart_init(0, &uart_config);  // Console/Debug UART
    hal_uart_init(1, &uart_config);  // Device communication UART
    
    // Initialize SPI
    hal_spi_config_t spi_config = {
        .mode = HAL_SPI_MODE_MASTER,
        .clock_polarity = HAL_SPI_CPOL_LOW,
        .clock_phase = HAL_SPI_CPHA_1EDGE,
        .data_size = HAL_SPI_DATA_8BIT,
        .baudrate = 1000000  // 1MHz
    };
    
    hal_spi_init(0, &spi_config);
    hal_spi_init(1, &spi_config);
    
    // Initialize I2C
    hal_i2c_config_t i2c_config = {
        .speed = HAL_I2C_SPEED_STANDARD,
        .address_mode = HAL_I2C_ADDRESS_7BIT,
        .own_address = 0x30
    };
    
    hal_i2c_init(0, &i2c_config);
}

/**
 * @brief Initialize message routing table
 */
static void init_routing_table(void)
{
    memset(routing_table, 0, sizeof(routing_table));
    
    // Default routing rules
    routing_table[0] = (route_entry_t){PROTOCOL_UART, 0, PROTOCOL_SPI, 0, 1, 0};     // UART0 -> SPI0
    routing_table[1] = (route_entry_t){PROTOCOL_SPI, 0, PROTOCOL_UART, 0, 1, 0};     // SPI0 -> UART0
    routing_table[2] = (route_entry_t){PROTOCOL_UART, 1, PROTOCOL_I2C, 0, 1, 1};     // UART1 <-> I2C0
    routing_table[3] = (route_entry_t){PROTOCOL_I2C, 0, PROTOCOL_UART, 1, 1, 0};     // I2C0 -> UART1
    
    #ifdef ENABLE_ETHERNET
    routing_table[4] = (route_entry_t){PROTOCOL_ETHERNET, 0, PROTOCOL_UART, 0, 1, 1}; // ETH0 <-> UART0
    routing_table[5] = (route_entry_t){PROTOCOL_UART, 0, PROTOCOL_ETHERNET, 0, 1, 0}; // UART0 -> ETH0
    #endif
}

/**
 * @brief Enqueue message for processing
 */
static uint8_t enqueue_message(const message_t* msg)
{
    if (message_queue.count >= MESSAGE_QUEUE_SIZE) {
        return 0; // Queue full
    }
    
    memcpy(&message_queue.messages[message_queue.head], msg, sizeof(message_t));
    message_queue.head = (message_queue.head + 1) % MESSAGE_QUEUE_SIZE;
    message_queue.count++;
    
    return 1; // Success
}

/**
 * @brief Dequeue message for processing
 */
static uint8_t dequeue_message(message_t* msg)
{
    if (message_queue.count == 0) {
        return 0; // Queue empty
    }
    
    memcpy(msg, &message_queue.messages[message_queue.tail], sizeof(message_t));
    message_queue.tail = (message_queue.tail + 1) % MESSAGE_QUEUE_SIZE;
    message_queue.count--;
    
    return 1; // Success
}

/**
 * @brief Handle incoming UART data
 */
static void handle_uart_data(uint8_t channel)
{
    static uint8_t uart_buffer[MAX_MESSAGE_SIZE];
    static uint16_t uart_index = 0;
    
    while (hal_uart_data_available(channel)) {
        uint8_t byte = hal_uart_receive_byte(channel);
        
        if (byte == '\n' || byte == '\r' || uart_index >= MAX_MESSAGE_SIZE - 1) {
            if (uart_index > 0) {
                // Create message
                message_t msg = {0};
                msg.type = MSG_TYPE_DATA;
                msg.source_protocol = PROTOCOL_UART;
                msg.source_channel = channel;
                msg.length = uart_index;
                msg.timestamp = system_time_ms;
                msg.sequence = message_sequence++;
                
                memcpy(msg.data, uart_buffer, uart_index);
                
                // Enqueue for routing
                if (!enqueue_message(&msg)) {
                    printf("Warning: Message queue full, dropping UART message\n");
                }
            }
            uart_index = 0;
        } else {
            uart_buffer[uart_index++] = byte;
        }
    }
}

/**
 * @brief Handle incoming SPI data
 */
static void handle_spi_data(uint8_t channel)
{
    uint8_t spi_buffer[MAX_MESSAGE_SIZE];
    uint16_t bytes_received = 0;
    
    // Check if SPI data is available (implementation specific)
    if (hal_spi_data_available && hal_spi_data_available(channel)) {
        bytes_received = hal_spi_receive(channel, spi_buffer, sizeof(spi_buffer), 100);
        
        if (bytes_received > 0) {
            message_t msg = {0};
            msg.type = MSG_TYPE_DATA;
            msg.source_protocol = PROTOCOL_SPI;
            msg.source_channel = channel;
            msg.length = bytes_received;
            msg.timestamp = system_time_ms;
            msg.sequence = message_sequence++;
            
            memcpy(msg.data, spi_buffer, bytes_received);
            
            if (!enqueue_message(&msg)) {
                printf("Warning: Message queue full, dropping SPI message\n");
            }
        }
    }
}

/**
 * @brief Handle incoming I2C data
 */
static void handle_i2c_data(uint8_t channel)
{
    // I2C is typically master-initiated, so this would handle slave mode reception
    // Implementation depends on specific I2C slave functionality
    
    // For master mode, we would poll configured I2C devices
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        if (connections[i].protocol == PROTOCOL_I2C && 
            connections[i].channel == channel && 
            connections[i].status) {
            
            uint8_t i2c_buffer[16];
            hal_status_t status = hal_i2c_master_receive(channel, 
                                                         connections[i].address, 
                                                         i2c_buffer, 
                                                         sizeof(i2c_buffer), 
                                                         100);
            
            if (status == HAL_OK) {
                message_t msg = {0};
                msg.type = MSG_TYPE_DATA;
                msg.source_protocol = PROTOCOL_I2C;
                msg.source_channel = channel;
                msg.length = sizeof(i2c_buffer);
                msg.timestamp = system_time_ms;
                msg.sequence = message_sequence++;
                
                memcpy(msg.data, i2c_buffer, sizeof(i2c_buffer));
                
                if (!enqueue_message(&msg)) {
                    printf("Warning: Message queue full, dropping I2C message\n");
                }
                
                connections[i].last_activity = system_time_ms;
            }
        }
    }
}

/**
 * @brief Route message based on routing table
 */
static void route_message(message_t* msg)
{
    for (int i = 0; i < ROUTING_TABLE_SIZE; i++) {
        route_entry_t* route = &routing_table[i];
        
        if (route->enabled &&
            route->source_protocol == msg->source_protocol &&
            route->source_channel == msg->source_channel) {
            
            // Update destination
            msg->dest_protocol = route->dest_protocol;
            msg->dest_channel = route->dest_channel;
            
            // Send message
            send_message(msg);
            
            total_messages_processed++;
            break;
        }
    }
}

/**
 * @brief Send message to destination protocol
 */
static void send_message(const message_t* msg)
{
    switch (msg->dest_protocol) {
        case PROTOCOL_UART:
            hal_uart_transmit(msg->dest_channel, msg->data, msg->length, 1000);
            hal_uart_transmit(msg->dest_channel, (uint8_t*)"\n", 1, 100);
            break;
            
        case PROTOCOL_SPI:
            hal_spi_transmit(msg->dest_channel, msg->data, msg->length, 1000);
            break;
            
        case PROTOCOL_I2C:
            // Find target device address
            for (int i = 0; i < MAX_CONNECTIONS; i++) {
                if (connections[i].protocol == PROTOCOL_I2C &&
                    connections[i].channel == msg->dest_channel &&
                    connections[i].status) {
                    hal_i2c_master_transmit(msg->dest_channel,
                                          connections[i].address,
                                          msg->data,
                                          msg->length,
                                          1000);
                    break;
                }
            }
            break;
            
        case PROTOCOL_ETHERNET:
            // Ethernet implementation would go here
            printf("Ethernet send not implemented\n");
            break;
    }
}

/**
 * @brief Process queued messages
 */
static void process_messages(void)
{
    message_t msg;
    
    while (dequeue_message(&msg)) {
        // Route message based on routing table
        route_message(&msg);
        
        // Optional: Log message for debugging
        #ifdef DEBUG_MESSAGES
        printf("MSG: %s->%s, Type:%d, Len:%d, Seq:%d\n",
               protocol_names[msg.source_protocol],
               protocol_names[msg.dest_protocol],
               msg.type,
               msg.length,
               msg.sequence);
        #endif
    }
}

/**
 * @brief Process console commands
 */
static void process_commands(void)
{
    static char cmd_buffer[64];
    static uint8_t cmd_index = 0;
    
    if (hal_uart_data_available(0)) {
        char c = hal_uart_receive_byte(0);
        
        if (c == '\n' || c == '\r') {
            cmd_buffer[cmd_index] = '\0';
            
            if (strcmp(cmd_buffer, "status") == 0) {
                print_status();
            }
            else if (strcmp(cmd_buffer, "connections") == 0) {
                print_connections();
            }
            else if (strcmp(cmd_buffer, "routes") == 0) {
                print_routing_table();
            }
            else if (strncmp(cmd_buffer, "enable ", 7) == 0) {
                // Enable route command: enable <route_index>
                int route_idx = atoi(cmd_buffer + 7);
                if (route_idx >= 0 && route_idx < ROUTING_TABLE_SIZE) {
                    routing_table[route_idx].enabled = 1;
                    printf("Route %d enabled\n", route_idx);
                }
            }
            else if (strncmp(cmd_buffer, "disable ", 8) == 0) {
                // Disable route command: disable <route_index>
                int route_idx = atoi(cmd_buffer + 8);
                if (route_idx >= 0 && route_idx < ROUTING_TABLE_SIZE) {
                    routing_table[route_idx].enabled = 0;
                    printf("Route %d disabled\n", route_idx);
                }
            }
            else if (strcmp(cmd_buffer, "help") == 0) {
                printf("Commands: status, connections, routes, enable <n>, disable <n>, help\n");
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
    printf("\n=== Communication Gateway Status ===\n");
    printf("System Time: %lu ms\n", system_time_ms);
    printf("Messages Processed: %lu\n", total_messages_processed);
    printf("Queue Usage: %d/%d messages\n", message_queue.count, MESSAGE_QUEUE_SIZE);
    printf("Active Connections: %d\n", 
           (connections[0].status + connections[1].status + connections[2].status + 
            connections[3].status + connections[4].status + connections[5].status));
    printf("\n");
}

/**
 * @brief Print connection status
 */
static void print_connections(void)
{
    printf("\n=== Connection Status ===\n");
    const char* protocol_names[] = {"UART", "SPI", "I2C", "ETH", "CAN"};
    
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        if (connections[i].protocol < 5) {
            printf("[%d] %s Ch%d: %s - %s (Last: %lu ms ago)\n",
                   i,
                   protocol_names[connections[i].protocol],
                   connections[i].channel,
                   connections[i].name,
                   connections[i].status ? "ACTIVE" : "INACTIVE",
                   system_time_ms - connections[i].last_activity);
        }
    }
    printf("\n");
}

/**
 * @brief Print routing table
 */
static void print_routing_table(void)
{
    printf("\n=== Routing Table ===\n");
    const char* protocol_names[] = {"UART", "SPI", "I2C", "ETH", "CAN"};
    
    for (int i = 0; i < ROUTING_TABLE_SIZE; i++) {
        route_entry_t* route = &routing_table[i];
        if (route->source_protocol < 5 && route->dest_protocol < 5) {
            printf("[%d] %s%d -> %s%d: %s %s\n",
                   i,
                   protocol_names[route->source_protocol], route->source_channel,
                   protocol_names[route->dest_protocol], route->dest_channel,
                   route->enabled ? "ON" : "OFF",
                   route->bidirectional ? "(Bidirectional)" : "");
        }
    }
    printf("\n");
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
        while(1);
    }
    
    // Configure system clock
    status = hal_system_clock_config();
    if (status != HAL_OK) {
        while(1);
    }
    
    // Initialize communication connections
    init_connections();
    
    // Initialize routing table
    init_routing_table();
    
    printf("\n=== Communication Gateway Started ===\n");
    printf("Type 'help' for available commands\n\n");
    
    uint32_t last_poll_time = 0;
    uint32_t last_status_time = 0;
    
    // Main application loop
    while (1) {
        system_time_ms = hal_get_tick();
        
        // Poll communication interfaces
        if ((system_time_ms - last_poll_time) >= 50) {  // 20Hz polling
            handle_uart_data(1);  // Device UART (console is handled separately)
            handle_spi_data(0);
            handle_spi_data(1);
            handle_i2c_data(0);
            
            last_poll_time = system_time_ms;
        }
        
        // Process queued messages
        process_messages();
        
        // Process console commands
        process_commands();
        
        // Periodic status (every 30 seconds)
        if ((system_time_ms - last_status_time) >= 30000) {
            print_status();
            last_status_time = system_time_ms;
        }
        
        // Small delay
        hal_delay_ms(10);
    }
    
    return 0;
}
