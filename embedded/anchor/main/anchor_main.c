// Embedded anchor main.c program
/*
  main.c contents:
  - Initialize app-facing ports
  - Publish location estimates
*/

/*
  Hardware ports used:
  - DWM3000: GP-SPI2 (MOSI/MISO/SCLK/CS), IRQ/reset GPIOs
  - LCD display: I2C SDA/SCL
  - WiFi: ESP32-C3 radio
  - [insert GPIOs later]
*/

/*
  Edit history:
  - 10/27/2026: main.c initial skeleton, documentation
  - 10/30/2026: main.c decisions
  - 11/1/2026: main.c implementation of decisions
*/

/*
  Decisions:
  - 500 ms shared tag ranging cycles
  - Staggered ranging slots
  - Backend handles self-calibration and trilateration calculations
  - LCD after 10 minute network outage, display WiFi outage and reboot needed
  - LCD while retrying connection display reconnection attempt and how much time till next reboot required
  - If no antenna-delay value stored, keep Wi-Fi/LCD/console running, show "UWB needs cal" / "Serial: uwbcal" and skip UWB init
*/

/*
  Source Links:
  - ESP-IDF FreeRTOS https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/freertos.html
  - Qorvo DWM3000 https://www.qorvo.com/products/p/DWM3000
*/

// Libraries
#include "esp_log.h" // log confirmation strings
#include "esp_err.h"
#include "freertos/FreeRTOS.h" // real-time systems
#include "freertos/task.h"
#include "anchor_ports.h" // anchor port information
#include "uwb_calibration.h" // anchor calibration header

// Initialize tag pointer to be implemented in ESP functions
static const char *TAG = "anchor";

// Start anchor app main function
void app_main(void)
{
  ESP_LOGI(TAG, "NPLH anchor application started");
  /*
    Start calibration store and serial console before checking for
    saved antenna delay. This lets user calibrate from console even
    when UWB cannot start.
  */
  esp_err_t uwb_result = uwb_calibration_init();
  if (uwb_result != ESP_OK) 
  {
    ESP_LOGE(TAG, "UWB init failed: %s", esp_err_to_name(uwb_result));
  }

  esp_err_t console = uwb_calibration_start_console();
    if (console != ESP_OK) 
    {
        ESP_LOGE(TAG, "Serial calibration console failed: %s", esp_err_to_name(console));
    }
  
  // UWB needs stored antenna delay. If none available, keep other services
  // running and skip all UWB work until calibration set.
  uint16_t antenna_delay_dtu = 0;
  esp_err_t calibration =
        (uwb_result == ESP_OK) ? uwb_calibration_load(&antenna_delay_dtu) : uwb_result;
    esp_err_t uwb =
        (calibration == ESP_OK) ? anchor_uwb_init(antenna_delay_dtu) : ESP_ERR_INVALID_STATE;

    if (calibration != ESP_OK) 
    {
        ESP_LOGW(TAG,
                 "No usable antenna delay; UWB disabled until "
                 "`uwbcal set <delay_dtu>` then reboot");
    }

 // start network and LCD even if UWB calibration missing
    esp_err_t net = anchor_network_init();
    esp_err_t lcd = anchor_lcd_init();

    ESP_LOGI(TAG, "Ports UWB=%s Wi-Fi=%s LCD=%s",
             esp_err_to_name(uwb),
             esp_err_to_name(net),
             esp_err_to_name(lcd));

  // Show whether anchor ready to range or needs calibration.
    if (lcd == ESP_OK) 
    {
        if (calibration == ESP_OK) 
        {
            (void)anchor_lcd_show_status("Anchor ready", "Range service");
        } 
        else // "cal" = calibration
        {
            (void)anchor_lcd_show_status("UWB needs cal", "Serial: uwbcal");
        }
    }

  // Temporary polling until more energy-conscious alternatives introduced
  for (;;)
  {
    // w/o calibration, leave Wi-Fi/LCD/console alive but do not call UWB functions
    if (calibration == ESP_OK) 
    {
      /*
        Relay backend commands to the UWB layer 
        replaces old position-only polling
      */
      anchor_command_t command = {0};
      if (anchor_network_next_command(&command) == ESP_OK && anchor_uwb_forward_command(&command) != ESP_OK) 
      {
        ESP_LOGW(TAG, "UWB command relay failed");
      }

      // Send tag Locate acks back to backend
      anchor_locate_ack_t ack = {0};
      if (anchor_uwb_next_locate_ack(&ack) == ESP_OK && anchor_network_send_locate_ack(&ack) != ESP_OK) 
      {
        ESP_LOGW(TAG, "Could not forward tag Locate acknowledgement");
      }

      // Pair-calibration reports sent separately from tag ranges
      // allows backend to handle self-calibration
      anchor_pair_range_t pair = {0};
      if (anchor_uwb_next_pair_calibration(&pair) == ESP_OK && pair.valid &&
          anchor_network_send_calibration(&pair) != ESP_OK) 
      {
        ESP_LOGW(TAG, "Calibration report send failed");
      }

      // Publish DS-TWR ranges, backend uses ranges from anchors to calculate tag position
      anchor_range_t range = {0};
      esp_err_t result = anchor_uwb_next_ds_twr_range(&range);

      if (result == ESP_OK && range.valid) 
      {
        if (anchor_network_send_range(&range) != ESP_OK) 
        {
          ESP_LOGW(TAG, "Range report send failed");
        }
      } 
      else if (result == ESP_OK) 
      {
        ESP_LOGW(TAG, "Invalid range omitted from fix");
      } 
      else if (result != ESP_ERR_NOT_SUPPORTED && result != ESP_ERR_TIMEOUT) 
      {
        ESP_LOGW(TAG, "DS-TWR read failed: %s", esp_err_to_name(result));
      }
    }

    // Poll frequently so port layer can align work with shared 500 ms cycle and staggered tag slots
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

