/*
    Checks: built-in WiFi, app WebSocket, I2C bus
    Test: 1.23 m value, using ESP-IDF master-bus API
    Sources:
    - https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/i2c.html
    - https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/api-guides/wifi-driver/index.html
    - https://docs.espressif.com/projects/esp-protocols/esp_websocket_client/docs/latest/index.html
*/

#include "embedded/anchor_ws_client.h"
#include "embedded/demo_wifi.h"
#include "driver/i2c_master.h"
#include "freertos.h"
#include <stdint.h>
// condition for ranging test
#ifdef CONFIG_DEMO_TEST_UWB
#include "uwb_port.h"
#endif

static const char *TAG = "anchor_test";

static void scan_i2c(void)
{
    i2c_master_bus_config_t config =
    {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = CONFIG_DEMO_I2C_SDA_GPIO,
        .scl_io_num = CONFIG_DEMO_I2C_SCL_GPIO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&config, &bus));
    ESP_LOGI(TAG, "I2C testing on SDA at %d, SCL at %d",
            CONFIG_DEMO_I2C_SDA_GPIO,
            CONFIG_DEMO_I2C_SCL_GPIO);
    // record found addresses communicating over I2C
    // addr = address
    int found = 0;
    for (uint8_t addr = 0x08; addr < 0x78; addr++)
    {
        if (i2c_master_probe(bus,addr,30) == ESP_OK)
        {
            ESP_LOGI(TAG, "I2C address 0x%02X response", addr);
            found++;
        }
    }
    if (!found)
        ESP_LOGE(TAG, "No I2C responses");
    ESP_ERROR_CHECK(i2c_del_master_bus(bus));
}

void app_main(void)
{
    ESP_ERROR_CHECK(demo_wifi_start());
    ESP_LOGI(TAG, "WiFi has IP address");
    #ifdef CONFIG_DEMO_TEST_UWB
        if(uwb_init())
            ESP_LOGI(TAG, "DWM3000 Initialized");
        else
            ESP_LOGE(TAG, "DWM3000 Not Initialized");
    #else
        ESP_LOGW(TAG, "DWM3000 skipped, add port and enable DEMO_TEST_UWB");
    #endif
        ESP_ERROR_CHECK(anchor_ws_start("ws://" CONFIG_DEMO_APP_HOST ":3000"));
        scan_i2c();
        ESP_LOGI(TAG, "App should show 1.23 m range after WebSocket connects");
        while (true)
        {
            // check backend-anchor path
            // not ranging
            esp_err_t result = anchor_ws_send_range(1.23f);
            if (result == ESP_OK)
                ESP_LOGI(TAG, "WebSocket message sent");
            else
                ESP_LOGW(TAG, "Awaiting WebSocket message");
            // test tag blink communication
            anchor_blink_t blink;
            if ( anchor_ws_take_blink(&blink, 0))
            {
                ESP_LOGI(TAG, "Received blink command");
                anchor_ws_send_blink_ack(); // confirms websocket round-trip
            }
            vTaskDelay(pdMS_TO_TICKS(2000)); // short delay between testing
        }
}