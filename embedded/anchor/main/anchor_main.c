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

// Initialize tag pointer to be implemented in ESP functions
static const char *TAG = "anchor";

// Start main function
void app_main(void)
{
  ESP_LOGI(TAG, "NPLH anchor application started");
  // Make missing ports/integration visible
  // UWB check
  esp_err_t uwb_result = anchor_uwb_init();
  // Network check
  esp_err_t network_result = anchor_network_init();
  // LCD check
  esp_err_t lcd_result = anchor_lcd_init();

  // Port status message in log = success
  ESP_LOGI(TAG, "Port status: UWB = %s network = %s LCD = %s ", 
            esp_err_to_name(uwb_result),
            esp_err_to_name(network_result),
            esp_err_to_name(lcd_result))
  // Check if any missing port connections
    // Port status message = failure
  if (uwb_result != ESP_OK || netowrk_result != ESP_OK || lcd_result != ESP_OK)
  {
    ESP_LOGW(TAG, "One or more hardware/network ports are unavailable");
  }
  
  // Implement LCD status message for anchor
  (void)anchor_lcd_show_status("Anchor started", "Waiting for UWB");
  
  // Temporary polling until more energy-conscious alternatives introduced
  for (;;)
  {
    // initialize anchor position
    anchor_position_t position = {0};
    // calculate calibrated anchor position
    esp_err_t result = anchor_uwb_next_position(&position);
    
    // if the result is passed by ESP, check validity
    if (result == ESP_OK)
    {
      if (position.valid)
      {
        // send anchor position
        esp_err_t send_result = anchor_network_send_position(&position);
        // if the result is not passed by ESP, log error
        if (send_result != ESP_OK)
        {
          ESP_LOGW(TAG, "Unable to publish position: %s", esp_err_to_name(send_result));
        }
        // log the tag name, position
        ESP_LOGI(TAG, "Tag %s position %.2f, %.2f cm", position.tag_id, position.x_cm, position.y_cm);
        
        // LCD status message
        (void)anchor_lcd_show_status("Position updated", position.tag_id);
      }
      // otherwise/invalid position
      else
      {
        // log invalid position estimate
        ESP_LOGW(TAG, "Invalid position estimate returned");
      }
    }
    // else if the result is not passed, and not issue with unsupported or timeout issues
    else if (result != ESP_ERR_NOT_SUPPORTED && result != ESP_ERR_TIMEOUT)
    {
      // log that the position read failed
      ESP_LOGW(TAG, "UWB position reading failed: %s", esp_err_to_name(result));
    }
    // small delay for system timing
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

