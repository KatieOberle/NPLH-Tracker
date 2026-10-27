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
