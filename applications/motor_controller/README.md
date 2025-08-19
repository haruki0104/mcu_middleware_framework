# motor_controller

## Description

Brief description of your application.

## Features

- Feature 1
- Feature 2
- Feature 3

## Hardware Requirements

- MCU: STM32G474xx or TI C2000 F28P55x
- Additional hardware requirements...

## Configuration

The application can be configured through `app_config.h`:

- `APP_LED_PIN`: LED pin configuration
- `APP_UART_BAUDRATE`: UART communication speed
- `APP_MAIN_LOOP_DELAY_MS`: Main loop delay

## Building

```bash
# Build for STM32
make TARGET_PLATFORM=STM32 TARGET_MCU=STM32G474xx motor_controller

# Build for TI C2000
make TARGET_PLATFORM=TI_C2000 TARGET_MCU=F28P55x motor_controller
```

## Usage

1. Flash the firmware to your target MCU
2. Connect UART for debugging (115200 baud)
3. Follow the application-specific instructions

## Troubleshooting

Common issues and solutions...

## Author

Your Name - your.email@example.com

## License

This project is licensed under the same license as the MCU Middleware Framework.
