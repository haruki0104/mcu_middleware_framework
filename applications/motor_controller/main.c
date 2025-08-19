/**
 * @file main.c
 * @brief motor_controller - MCU Middleware Framework Application
 * @author Your Name
 * @date 2025-08-19
 */

#include "hal.h"
#include "platform_config.h"
#include "app_config.h"

/**
 * @brief Application main function
 * @return int Exit status
 */
int main(void)
{
    hal_status_t status;
    
    // Initialize the HAL system
    status = hal_system_init();
    if (status != HAL_OK) {
        // Handle initialization error
        while(1);
    }
    
    // Configure system clock
    status = hal_system_clock_config();
    if (status != HAL_OK) {
        // Handle clock configuration error
        while(1);
    }
    
    // TODO: Add your application code here
    
    // Main application loop
    while (1) {
        // TODO: Implement your application logic
        
        // Small delay to prevent overwhelming the system
        hal_delay_ms(100);
    }
    
    return 0;
}
