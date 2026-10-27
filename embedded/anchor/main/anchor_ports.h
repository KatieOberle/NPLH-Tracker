// Embedded anchor anchor_ports.h header
/*
  anchor_ports contents:
  - Anchor hardware port declarations to use in anchor firmware
*/

/*
  Hardware ports used:
  - DWM3000: GP-SPI2, IRQ
  - LCD display: I2C
  - WiFi: WebSocket
  - [insert GPIOs later]
*/

/*
  Edit history:
  - 10/27/2026: anchor_ports.h initial skeleton, documentation
*/

/*
  Source Links:
  - ESP-IDF SPI https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/spi_master.html
  - ESP-IDF I2C https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/i2c.html
*/

// Libraries
#pragma once // prevent circular dependency issues, standard for header files
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

// data struct returned from anchor trilateration

// DWM3000 port - need to configure GP-SPI2, CS, IRQ, reset/wake

// LCD port - need to call student written driver

// Network port - needs to connect over WiFi radio and send JSON contract
