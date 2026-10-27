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
typedef struct
{
  char tag_id[32]; // associated tag ID
  int64_t timestamp_ms; // timestamp for time logging/verification
  // tag coordinates (x,y) in cm
  float x_cm;
  float y_cm;
  // check that measurement is valid/within covered range
  bool valid;
} anchor_position_t;

// DWM3000 port - need to configure GP-SPI2, CS, IRQ, reset/wake
esp_err_t anchor_uwb_init(void);
esp_err_t anchor_uwb_next_position(anchor_position_t *position);

// LCD port - need to call student written driver
esp_err_t anchor_lcd_init(void);
esp_err_t anchor_lcd_show_status(const char *line1, const char *line2);

// Network port - needs to connect over WiFi radio and send JSON contract
esp_err_t anchor_network_init(void);
esp_err_t anchor_network_send_position(const anchor_position_t *position);
