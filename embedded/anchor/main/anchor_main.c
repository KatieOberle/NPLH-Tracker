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

// Start main function
void app_main(void)
{
  // Make missing ports/integration visible
  // UWB check
  // Network check
  // LCD check

  // Port status message in log = success
  
  // Check if any missing port connections
    // Port status message = failure
  
  // Implement LCD status message for anchor

  // Temporary polling until more energy-conscious alternatives introduced
  for (;;)
  {
    // initialize anchor position
    // calculate calibrated anchor position
    // if the result is passed by ESP, check validity
      // if position is valid
        // send anchor position
        // if the result is not passed by ESP, log error
        // log the tag name, position
        // LCD status message
      // otherwise/invalid position
        // log invalid position estimate
    // else if the result is not passed, and not issue with unsupported or timeout issues
      // log that the position read failed

    // small delay for system timing
  }
}

