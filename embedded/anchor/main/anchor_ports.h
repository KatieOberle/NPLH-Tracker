// Embedded anchor anchor_ports.h header
/*
  anchor_ports contents:
  - Anchor hardware port declarations to use in anchor firmware
  - Anchor app-facing contracts for DS-TWR
  - Anchor pair calibration
  - UWB downlink commands (backend -> anchor -> UWB)
  - ACK forwarding
  - Wi-Fi and LCD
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
  - 11/2/2026: make ports header compatible with decisions/improvements in anchor_main.c
*/

/*
  Decisions:
  - each anchor reports its local tag range
  - backend self-calibrates pair ranges and calculates trilateration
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

// data structs returned from anchor trilateration
typedef struct 
{ 
  char anchor_id[32]; 
  char tag_id[32]; 
  char cycle_id[32]; 
  int64_t timestamp_ms; 
  float range_m; 
  bool valid; 
} anchor_range_t;

typedef struct 
{ 
  char anchor_id[32]; 
  char peer_anchor_id[32];
  int64_t timestamp_ms; 
  float range_m; 
  bool valid; 
} anchor_pair_range_t; // used for relative calibration

typedef struct 
{ 
  char type[24]; 
  char request_id[40]; 
  char tag_id[32]; 
  char status[16]; 
  uint32_t duration_ms; 
  int64_t expires_at_ms; 
  int64_t timestamp_ms; 
} anchor_command_t;

typedef struct 
{ 
  char request_id[40]; 
  char tag_id[32]; char status[16]; 
  int64_t timestamp_ms; 
} anchor_locate_ack_t; // ack for scheduling

// pass non volatile delay, real DW3000 port applies value to both TX and RX
esp_err_t anchor_uwb_init(uint16_t antenna_delay_dtu);

// DS-TWR retry permitted only if all anchor slots still meet shared 500 ms cycle deadline
esp_err_t anchor_uwb_next_ds_twr_range(anchor_range_t *range);
esp_err_t anchor_uwb_next_pair_calibration(anchor_pair_range_t *range);

// queue/forward addressed commands during tag listening slots, discard after expires_at_ms
esp_err_t anchor_uwb_forward_command(const anchor_command_t *command);
esp_err_t anchor_uwb_next_locate_ack(anchor_locate_ack_t *ack);
esp_err_t anchor_network_init(void);
esp_err_t anchor_network_send_range(const anchor_range_t *range);
esp_err_t anchor_network_send_calibration(const anchor_pair_range_t *range);
esp_err_t anchor_network_next_command(anchor_command_t *command);
esp_err_t anchor_network_send_locate_ack(const anchor_locate_ack_t *ack);
esp_err_t anchor_lcd_init(void);
esp_err_t anchor_lcd_show_status(const char *line1, const char *line2);