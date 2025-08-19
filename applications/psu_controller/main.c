/**
 * @file main.c
 * @brief PSU Controller Application - Advanced Power Supply Unit Control System
 * @author MCU Middleware Framework
 * @date 2024
 * 
 * @description
 * This application implements a comprehensive PSU controller that:
 * - Controls multiple voltage rails with precise regulation
 * - Implements advanced protection mechanisms (OVP, UVP, OCP, OTP)
 * - Provides real-time monitoring and telemetry
 * - Supports remote control via multiple interfaces
 * - Implements power sequencing and soft-start
 * - Features comprehensive fault detection and recovery
 * - Optimized for TI C2000 platform with TI-RTOS support
 */

#include "hal.h"
#include "platform_config.h"
#include "app_config.h"

#ifdef USE_TI_RTOS
#include <ti/sysbios/BIOS.h>
#include <ti/sysbios/knl/Task.h>
#include <ti/sysbios/knl/Clock.h>
#include <ti/sysbios/knl/Semaphore.h>
#include <ti/sysbios/knl/Mailbox.h>
#include <xdc/std.h>
#include <xdc/runtime/System.h>
#endif

#include <string.h>
#include <stdio.h>
#include <math.h>

// PSU Configuration
#define MAX_VOLTAGE_RAILS       4
#define MAX_ADC_CHANNELS        8
#define PWM_FREQUENCY_HZ        100000  // 100kHz switching frequency
#define CONTROL_LOOP_FREQ_HZ    10000   // 10kHz control loop
#define TELEMETRY_FREQ_HZ       10      // 10Hz telemetry update

// Protection limits
#define OVP_THRESHOLD_PERCENT   110     // 110% of nominal voltage
#define UVP_THRESHOLD_PERCENT   85      // 85% of nominal voltage
#define OCP_THRESHOLD_PERCENT   120     // 120% of nominal current
#define OTP_THRESHOLD_C         85      // 85°C temperature threshold

// Control parameters
#define PID_KP_DEFAULT          0.5f
#define PID_KI_DEFAULT          0.1f
#define PID_KD_DEFAULT          0.01f
#define SOFT_START_TIME_MS      100

// Data structures
typedef enum {
    PSU_STATE_OFF = 0,
    PSU_STATE_SOFT_START,
    PSU_STATE_REGULATION,
    PSU_STATE_FAULT,
    PSU_STATE_SHUTDOWN
} psu_state_t;

typedef enum {
    FAULT_NONE = 0,
    FAULT_OVP = (1 << 0),       // Over-voltage protection
    FAULT_UVP = (1 << 1),       // Under-voltage protection
    FAULT_OCP = (1 << 2),       // Over-current protection
    FAULT_OTP = (1 << 3),       // Over-temperature protection
    FAULT_COMM = (1 << 4),      // Communication fault
    FAULT_HARDWARE = (1 << 5)   // Hardware fault
} fault_flags_t;

typedef struct {
    float kp, ki, kd;           // PID coefficients
    float integral;             // Integral accumulator
    float previous_error;       // Previous error for derivative
    float output_min, output_max; // Output limits
} pid_controller_t;

typedef struct {
    uint8_t rail_id;
    uint8_t enabled;
    psu_state_t state;
    
    // Setpoints and measurements
    float voltage_setpoint;     // Target voltage (V)
    float current_limit;        // Current limit (A)
    float voltage_measured;     // Measured voltage (V)
    float current_measured;     // Measured current (A)
    
    // Control
    pid_controller_t voltage_pid;
    pid_controller_t current_pid;
    uint16_t pwm_duty_cycle;    // PWM duty cycle (0-1000)
    
    // Protection
    fault_flags_t fault_status;
    uint32_t fault_count;
    uint32_t last_fault_time;
    
    // Configuration
    uint8_t adc_voltage_channel;
    uint8_t adc_current_channel;
    uint8_t pwm_channel;
    uint8_t enable_gpio_pin;
    
    char name[16];
} voltage_rail_t;

typedef struct {
    float temperature;          // System temperature (°C)
    float input_voltage;        // Input voltage (V)
    uint32_t uptime_seconds;    // System uptime
    uint32_t total_energy_wh;   // Total energy delivered (Wh)
    uint16_t efficiency_percent; // Overall efficiency
    fault_flags_t system_faults;
} psu_telemetry_t;

// Global variables
static voltage_rail_t voltage_rails[MAX_VOLTAGE_RAILS];
static psu_telemetry_t telemetry;
static uint32_t system_time_ms = 0;
static uint8_t psu_enabled = 0;

#ifdef USE_TI_RTOS
// RTOS objects
static Task_Handle controlTaskHandle;
static Task_Handle telemetryTaskHandle;
static Task_Handle commTaskHandle;
static Semaphore_Handle adcSemaphore;
static Mailbox_Handle commandMailbox;

// Task stacks
static Char controlTaskStack[1024];
static Char telemetryTaskStack[512];
static Char commTaskStack[512];

// Task parameters
static Task_Params controlTaskParams;
static Task_Params telemetryTaskParams;
static Task_Params commTaskParams;
#endif

// Function prototypes
static void init_psu_system(void);
static void init_voltage_rails(void);
static void control_loop(void);
static void update_telemetry(void);
static void process_commands(void);
static void handle_faults(void);
static float pid_update(pid_controller_t* pid, float setpoint, float measured, float dt);
static void soft_start_rail(voltage_rail_t* rail);
static void shutdown_rail(voltage_rail_t* rail);
static void print_telemetry(void);
static uint8_t check_protection_limits(voltage_rail_t* rail);

#ifdef USE_TI_RTOS
// RTOS task functions
static Void controlTask(UArg arg0, UArg arg1);
static Void telemetryTask(UArg arg0, UArg arg1);
static Void commTask(UArg arg0, UArg arg1);
static Void adcCallback(void);
#endif

/**
 * @brief Initialize PID controller
 */
static void init_pid_controller(pid_controller_t* pid, float kp, float ki, float kd, 
                               float output_min, float output_max)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->integral = 0.0f;
    pid->previous_error = 0.0f;
    pid->output_min = output_min;
    pid->output_max = output_max;
}

/**
 * @brief Update PID controller
 */
static float pid_update(pid_controller_t* pid, float setpoint, float measured, float dt)
{
    float error = setpoint - measured;
    float derivative;
    float output;
    
    // Proportional term
    float proportional = pid->kp * error;
    
    // Integral term with windup protection
    pid->integral += error * dt;
    if (pid->integral > pid->output_max / pid->ki) {
        pid->integral = pid->output_max / pid->ki;
    } else if (pid->integral < pid->output_min / pid->ki) {
        pid->integral = pid->output_min / pid->ki;
    }
    
    // Derivative term
    derivative = pid->kd * (error - pid->previous_error) / dt;
    pid->previous_error = error;
    
    // Calculate output
    output = proportional + (pid->ki * pid->integral) + derivative;
    
    // Apply output limits
    if (output > pid->output_max) {
        output = pid->output_max;
    } else if (output < pid->output_min) {
        output = pid->output_min;
    }
    
    return output;
}

/**
 * @brief Initialize PSU system
 */
static void init_psu_system(void)
{
    // Initialize telemetry structure
    memset(&telemetry, 0, sizeof(telemetry));
    
    // Initialize ADC for voltage and current measurements
    hal_adc_config_t adc_config = {
        .resolution = HAL_ADC_RESOLUTION_12BIT,
        .sampling_time = HAL_ADC_SAMPLING_TIME_FAST,
        .trigger = HAL_ADC_TRIGGER_SOFTWARE
    };
    
    // Initialize all ADC channels
    for (int i = 0; i < MAX_ADC_CHANNELS; i++) {
        hal_adc_init(i, &adc_config);
    }
    
    // Initialize PWM for switching control
    hal_pwm_config_t pwm_config = {
        .frequency = PWM_FREQUENCY_HZ,
        .duty_cycle = 0,  // Start with 0% duty cycle
        .polarity = HAL_PWM_POLARITY_HIGH,
        .mode = HAL_PWM_MODE_PWM
    };
    
    // Initialize PWM channels
    for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
        hal_pwm_init(i, &pwm_config);
    }
    
    // Initialize GPIO for enable signals
    hal_gpio_config_t gpio_config = {
        .mode = HAL_GPIO_MODE_OUTPUT,
        .pull = HAL_GPIO_PULL_DOWN,
        .speed = HAL_GPIO_SPEED_HIGH
    };
    
    for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
        hal_gpio_init(HAL_GPIO_PORT_A, i, &gpio_config);
        hal_gpio_write(HAL_GPIO_PORT_A, i, 0);  // Start disabled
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
    
    // Initialize voltage rails
    init_voltage_rails();
}

/**
 * @brief Initialize voltage rails configuration
 */
static void init_voltage_rails(void)
{
    // Rail 0: 12V main supply
    voltage_rails[0] = (voltage_rail_t){
        .rail_id = 0,
        .enabled = 0,
        .state = PSU_STATE_OFF,
        .voltage_setpoint = 12.0f,
        .current_limit = 10.0f,
        .adc_voltage_channel = 0,
        .adc_current_channel = 1,
        .pwm_channel = 0,
        .enable_gpio_pin = 0,
        .fault_status = FAULT_NONE,
        .fault_count = 0
    };
    strcpy(voltage_rails[0].name, "12V_MAIN");
    
    // Rail 1: 5V supply
    voltage_rails[1] = (voltage_rail_t){
        .rail_id = 1,
        .enabled = 0,
        .state = PSU_STATE_OFF,
        .voltage_setpoint = 5.0f,
        .current_limit = 5.0f,
        .adc_voltage_channel = 2,
        .adc_current_channel = 3,
        .pwm_channel = 1,
        .enable_gpio_pin = 1,
        .fault_status = FAULT_NONE,
        .fault_count = 0
    };
    strcpy(voltage_rails[1].name, "5V_LOGIC");
    
    // Rail 2: 3.3V supply
    voltage_rails[2] = (voltage_rail_t){
        .rail_id = 2,
        .enabled = 0,
        .state = PSU_STATE_OFF,
        .voltage_setpoint = 3.3f,
        .current_limit = 3.0f,
        .adc_voltage_channel = 4,
        .adc_current_channel = 5,
        .pwm_channel = 2,
        .enable_gpio_pin = 2,
        .fault_status = FAULT_NONE,
        .fault_count = 0
    };
    strcpy(voltage_rails[2].name, "3V3_MCU");
    
    // Rail 3: -12V supply (for op-amps)
    voltage_rails[3] = (voltage_rail_t){
        .rail_id = 3,
        .enabled = 0,
        .state = PSU_STATE_OFF,
        .voltage_setpoint = -12.0f,
        .current_limit = 1.0f,
        .adc_voltage_channel = 6,
        .adc_current_channel = 7,
        .pwm_channel = 3,
        .enable_gpio_pin = 3,
        .fault_status = FAULT_NONE,
        .fault_count = 0
    };
    strcpy(voltage_rails[3].name, "NEG12V");
    
    // Initialize PID controllers for each rail
    for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
        init_pid_controller(&voltage_rails[i].voltage_pid, 
                           PID_KP_DEFAULT, PID_KI_DEFAULT, PID_KD_DEFAULT,
                           0.0f, 1000.0f);  // PWM duty cycle range
        
        init_pid_controller(&voltage_rails[i].current_pid,
                           PID_KP_DEFAULT * 0.5f, PID_KI_DEFAULT * 0.5f, PID_KD_DEFAULT * 0.5f,
                           0.0f, 1000.0f);
    }
}

/**
 * @brief Check protection limits for a voltage rail
 */
static uint8_t check_protection_limits(voltage_rail_t* rail)
{
    fault_flags_t new_faults = FAULT_NONE;
    float voltage_abs = fabsf(rail->voltage_measured);
    float setpoint_abs = fabsf(rail->voltage_setpoint);
    
    // Over-voltage protection
    if (voltage_abs > (setpoint_abs * OVP_THRESHOLD_PERCENT / 100.0f)) {
        new_faults |= FAULT_OVP;
    }
    
    // Under-voltage protection (only when enabled and not in soft-start)
    if (rail->state == PSU_STATE_REGULATION && 
        voltage_abs < (setpoint_abs * UVP_THRESHOLD_PERCENT / 100.0f)) {
        new_faults |= FAULT_UVP;
    }
    
    // Over-current protection
    if (rail->current_measured > (rail->current_limit * OCP_THRESHOLD_PERCENT / 100.0f)) {
        new_faults |= FAULT_OCP;
    }
    
    // Over-temperature protection
    if (telemetry.temperature > OTP_THRESHOLD_C) {
        new_faults |= FAULT_OTP;
    }
    
    // Update fault status
    if (new_faults != FAULT_NONE) {
        rail->fault_status |= new_faults;
        rail->fault_count++;
        rail->last_fault_time = system_time_ms;
        return 1; // Fault detected
    }
    
    return 0; // No faults
}

/**
 * @brief Soft start sequence for voltage rail
 */
static void soft_start_rail(voltage_rail_t* rail)
{
    static uint32_t soft_start_time = 0;
    
    if (rail->state != PSU_STATE_SOFT_START) {
        rail->state = PSU_STATE_SOFT_START;
        soft_start_time = system_time_ms;
        rail->pwm_duty_cycle = 0;
        
        // Enable the rail
        hal_gpio_write(HAL_GPIO_PORT_A, rail->enable_gpio_pin, 1);
    }
    
    uint32_t elapsed = system_time_ms - soft_start_time;
    
    if (elapsed < SOFT_START_TIME_MS) {
        // Gradually increase PWM duty cycle
        float progress = (float)elapsed / SOFT_START_TIME_MS;
        rail->pwm_duty_cycle = (uint16_t)(progress * 200);  // Start with 20% max
        hal_pwm_set_duty_cycle(rail->pwm_channel, rail->pwm_duty_cycle);
    } else {
        // Soft start complete, switch to regulation mode
        rail->state = PSU_STATE_REGULATION;
    }
}

/**
 * @brief Shutdown voltage rail
 */
static void shutdown_rail(voltage_rail_t* rail)
{
    rail->state = PSU_STATE_OFF;
    rail->enabled = 0;
    rail->pwm_duty_cycle = 0;
    
    // Disable PWM and GPIO
    hal_pwm_set_duty_cycle(rail->pwm_channel, 0);
    hal_gpio_write(HAL_GPIO_PORT_A, rail->enable_gpio_pin, 0);
    
    // Reset PID controllers
    rail->voltage_pid.integral = 0.0f;
    rail->voltage_pid.previous_error = 0.0f;
    rail->current_pid.integral = 0.0f;
    rail->current_pid.previous_error = 0.0f;
}

/**
 * @brief Main control loop
 */
static void control_loop(void)
{
    static uint32_t last_control_time = 0;
    uint32_t current_time = system_time_ms;
    
    if ((current_time - last_control_time) < (1000 / CONTROL_LOOP_FREQ_HZ)) {
        return; // Not time for control update yet
    }
    
    float dt = (current_time - last_control_time) / 1000.0f;
    last_control_time = current_time;
    
    for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
        voltage_rail_t* rail = &voltage_rails[i];
        
        if (!rail->enabled) {
            continue;
        }
        
        // Read ADC values
        hal_adc_start_conversion(rail->adc_voltage_channel);
        while (!hal_adc_is_conversion_complete(rail->adc_voltage_channel));
        uint16_t voltage_raw = hal_adc_get_value(rail->adc_voltage_channel);
        
        hal_adc_start_conversion(rail->adc_current_channel);
        while (!hal_adc_is_conversion_complete(rail->adc_current_channel));
        uint16_t current_raw = hal_adc_get_value(rail->adc_current_channel);
        
        // Convert ADC values to actual measurements
        // Assuming 12-bit ADC with 3.3V reference and appropriate scaling
        rail->voltage_measured = ((float)voltage_raw / 4095.0f) * 3.3f * VOLTAGE_DIVIDER_RATIO;
        rail->current_measured = ((float)current_raw / 4095.0f) * 3.3f / CURRENT_SENSE_RESISTOR;
        
        // Check protection limits
        if (check_protection_limits(rail)) {
            rail->state = PSU_STATE_FAULT;
            shutdown_rail(rail);
            continue;
        }
        
        // State machine
        switch (rail->state) {
            case PSU_STATE_OFF:
                if (rail->enabled) {
                    soft_start_rail(rail);
                }
                break;
                
            case PSU_STATE_SOFT_START:
                soft_start_rail(rail);
                break;
                
            case PSU_STATE_REGULATION:
                {
                    // Voltage regulation using PID
                    float voltage_error = rail->voltage_setpoint - rail->voltage_measured;
                    float voltage_output = pid_update(&rail->voltage_pid, 
                                                     rail->voltage_setpoint, 
                                                     rail->voltage_measured, 
                                                     dt);
                    
                    // Current limiting
                    if (rail->current_measured > rail->current_limit) {
                        float current_output = pid_update(&rail->current_pid,
                                                         rail->current_limit,
                                                         rail->current_measured,
                                                         dt);
                        voltage_output = fminf(voltage_output, current_output);
                    }
                    
                    // Update PWM duty cycle
                    rail->pwm_duty_cycle = (uint16_t)voltage_output;
                    hal_pwm_set_duty_cycle(rail->pwm_channel, rail->pwm_duty_cycle);
                }
                break;
                
            case PSU_STATE_FAULT:
                // Handle fault condition
                handle_faults();
                break;
                
            default:
                break;
        }
    }
}

/**
 * @brief Handle fault conditions
 */
static void handle_faults(void)
{
    for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
        voltage_rail_t* rail = &voltage_rails[i];
        
        if (rail->fault_status != FAULT_NONE) {
            // Log fault
            printf("FAULT on %s: 0x%02X at %lu ms\n", 
                   rail->name, rail->fault_status, rail->last_fault_time);
            
            // Shutdown rail
            shutdown_rail(rail);
            
            // Auto-recovery after delay (if not critical fault)
            if ((system_time_ms - rail->last_fault_time) > FAULT_RECOVERY_DELAY_MS &&
                !(rail->fault_status & (FAULT_OTP | FAULT_HARDWARE))) {
                rail->fault_status = FAULT_NONE;
                printf("Auto-recovery attempted for %s\n", rail->name);
            }
        }
    }
}

/**
 * @brief Update telemetry data
 */
static void update_telemetry(void)
{
    static uint32_t last_telemetry_time = 0;
    
    if ((system_time_ms - last_telemetry_time) < (1000 / TELEMETRY_FREQ_HZ)) {
        return;
    }
    
    last_telemetry_time = system_time_ms;
    
    // Read system temperature (assuming temperature sensor on ADC channel)
    // This would be implemented based on your specific temperature sensor
    telemetry.temperature = 25.0f; // Placeholder
    
    // Read input voltage
    // This would be implemented based on your input voltage sensing circuit
    telemetry.input_voltage = 24.0f; // Placeholder
    
    // Update uptime
    telemetry.uptime_seconds = system_time_ms / 1000;
    
    // Calculate total power and energy
    float total_power = 0.0f;
    for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
        if (voltage_rails[i].enabled) {
            total_power += fabsf(voltage_rails[i].voltage_measured * voltage_rails[i].current_measured);
        }
    }
    
    // Update energy (simple integration)
    static float last_power = 0.0f;
    telemetry.total_energy_wh += (total_power + last_power) * 0.5f * (1.0f / TELEMETRY_FREQ_HZ) / 3600.0f;
    last_power = total_power;
    
    // Calculate efficiency
    if (telemetry.input_voltage > 0.0f) {
        float input_power = telemetry.input_voltage * 2.0f; // Estimate input current
        telemetry.efficiency_percent = (uint16_t)((total_power / input_power) * 100.0f);
    }
}

/**
 * @brief Process UART commands
 */
static void process_commands(void)
{
    static char cmd_buffer[128];
    static uint8_t cmd_index = 0;
    
    if (hal_uart_data_available(0)) {
        char c = hal_uart_receive_byte(0);
        
        if (c == '\n' || c == '\r') {
            cmd_buffer[cmd_index] = '\0';
            
            // Parse commands
            if (strcmp(cmd_buffer, "status") == 0) {
                print_telemetry();
            }
            else if (strcmp(cmd_buffer, "enable") == 0) {
                psu_enabled = 1;
                for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
                    voltage_rails[i].enabled = 1;
                }
                printf("PSU enabled\n");
            }
            else if (strcmp(cmd_buffer, "disable") == 0) {
                psu_enabled = 0;
                for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
                    shutdown_rail(&voltage_rails[i]);
                }
                printf("PSU disabled\n");
            }
            else if (strncmp(cmd_buffer, "setvolt ", 8) == 0) {
                // Command: setvolt <rail> <voltage>
                int rail_id;
                float voltage;
                if (sscanf(cmd_buffer + 8, "%d %f", &rail_id, &voltage) == 2) {
                    if (rail_id >= 0 && rail_id < MAX_VOLTAGE_RAILS) {
                        voltage_rails[rail_id].voltage_setpoint = voltage;
                        printf("Rail %d voltage set to %.2fV\n", rail_id, voltage);
                    }
                }
            }
            else if (strncmp(cmd_buffer, "setcurr ", 8) == 0) {
                // Command: setcurr <rail> <current>
                int rail_id;
                float current;
                if (sscanf(cmd_buffer + 8, "%d %f", &rail_id, &current) == 2) {
                    if (rail_id >= 0 && rail_id < MAX_VOLTAGE_RAILS) {
                        voltage_rails[rail_id].current_limit = current;
                        printf("Rail %d current limit set to %.2fA\n", rail_id, current);
                    }
                }
            }
            else if (strcmp(cmd_buffer, "clearfaults") == 0) {
                for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
                    voltage_rails[i].fault_status = FAULT_NONE;
                }
                printf("All faults cleared\n");
            }
            else if (strcmp(cmd_buffer, "help") == 0) {
                printf("PSU Controller Commands:\n");
                printf("  status - Show system status\n");
                printf("  enable/disable - Enable/disable PSU\n");
                printf("  setvolt <rail> <voltage> - Set voltage\n");
                printf("  setcurr <rail> <current> - Set current limit\n");
                printf("  clearfaults - Clear all faults\n");
                printf("  help - Show this help\n");
            }
            
            cmd_index = 0;
        }
        else if (cmd_index < sizeof(cmd_buffer) - 1) {
            cmd_buffer[cmd_index++] = c;
        }
    }
}

/**
 * @brief Print telemetry data
 */
static void print_telemetry(void)
{
    printf("\n=== PSU Controller Status ===\n");
    printf("System Time: %lu ms\n", system_time_ms);
    printf("PSU Enabled: %s\n", psu_enabled ? "YES" : "NO");
    printf("Input Voltage: %.2fV\n", telemetry.input_voltage);
    printf("Temperature: %.1f°C\n", telemetry.temperature);
    printf("Uptime: %lu seconds\n", telemetry.uptime_seconds);
    printf("Total Energy: %.2f Wh\n", telemetry.total_energy_wh);
    printf("Efficiency: %d%%\n", telemetry.efficiency_percent);
    
    printf("\nVoltage Rails:\n");
    for (int i = 0; i < MAX_VOLTAGE_RAILS; i++) {
        voltage_rail_t* rail = &voltage_rails[i];
        printf("  [%d] %s: %s\n", i, rail->name, 
               rail->enabled ? "ENABLED" : "DISABLED");
        printf("      Setpoint: %.2fV, Measured: %.2fV\n", 
               rail->voltage_setpoint, rail->voltage_measured);
        printf("      Current: %.3fA (Limit: %.3fA)\n", 
               rail->current_measured, rail->current_limit);
        printf("      PWM: %d/1000, Faults: 0x%02X\n", 
               rail->pwm_duty_cycle, rail->fault_status);
    }
    printf("\n");
}

#ifdef USE_TI_RTOS
/**
 * @brief Control task for TI-RTOS
 */
static Void controlTask(UArg arg0, UArg arg1)
{
    while (1) {
        control_loop();
        Task_sleep(1); // Sleep for 1ms (assuming 1ms tick)
    }
}

/**
 * @brief Telemetry task for TI-RTOS
 */
static Void telemetryTask(UArg arg0, UArg arg1)
{
    while (1) {
        update_telemetry();
        Task_sleep(100); // Sleep for 100ms
    }
}

/**
 * @brief Communication task for TI-RTOS
 */
static Void commTask(UArg arg0, UArg arg1)
{
    while (1) {
        process_commands();
        Task_sleep(10); // Sleep for 10ms
    }
}

/**
 * @brief Initialize TI-RTOS tasks
 */
static void init_rtos_tasks(void)
{
    // Initialize semaphores
    Semaphore_Params semParams;
    Semaphore_Params_init(&semParams);
    adcSemaphore = Semaphore_create(0, &semParams, NULL);
    
    // Initialize mailbox for commands
    Mailbox_Params mbParams;
    Mailbox_Params_init(&mbParams);
    commandMailbox = Mailbox_create(sizeof(uint32_t), 8, &mbParams, NULL);
    
    // Control task (highest priority)
    Task_Params_init(&controlTaskParams);
    controlTaskParams.stackSize = sizeof(controlTaskStack);
    controlTaskParams.stack = &controlTaskStack;
    controlTaskParams.priority = 3;
    controlTaskHandle = Task_create(controlTask, &controlTaskParams, NULL);
    
    // Telemetry task (medium priority)
    Task_Params_init(&telemetryTaskParams);
    telemetryTaskParams.stackSize = sizeof(telemetryTaskStack);
    telemetryTaskParams.stack = &telemetryTaskStack;
    telemetryTaskParams.priority = 2;
    telemetryTaskHandle = Task_create(telemetryTask, &telemetryTaskParams, NULL);
    
    // Communication task (low priority)
    Task_Params_init(&commTaskParams);
    commTaskParams.stackSize = sizeof(commTaskStack);
    commTaskParams.stack = &commTaskStack;
    commTaskParams.priority = 1;
    commTaskHandle = Task_create(commTask, &commTaskParams, NULL);
}
#endif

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
    
    // Configure system clock for high performance
    status = hal_system_clock_config();
    if (status != HAL_OK) {
        while(1);
    }
    
    // Initialize PSU system
    init_psu_system();
    
    printf("\n=== PSU Controller Application Started ===\n");
    printf("Platform: TI C2000\n");
    #ifdef USE_TI_RTOS
    printf("RTOS: TI-RTOS enabled\n");
    #else
    printf("RTOS: Bare metal\n");
    #endif
    printf("Type 'help' for available commands\n\n");
    
    system_time_ms = hal_get_tick();
    
    #ifdef USE_TI_RTOS
    // Initialize RTOS tasks
    init_rtos_tasks();
    
    // Start BIOS scheduler
    BIOS_start();
    #else
    // Bare metal main loop
    uint32_t last_time = 0;
    
    while (1) {
        system_time_ms = hal_get_tick();
        
        // Control loop (high frequency)
        control_loop();
        
        // Telemetry update (medium frequency)
        update_telemetry();
        
        // Command processing (low frequency)
        process_commands();
        
        // Fault handling
        handle_faults();
        
        // Small delay to prevent overwhelming the system
        hal_delay_ms(1);
    }
    #endif
    
    return 0;
}
