/*
    Test LED blink, FXLS8974CF ID on I2C, UWB port
    Sources:
    - https://www.nxp.com/docs/en/data-sheet/FXLS8974CF.pdf
    - https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/i2c.html
    - https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/gpio.html
*/

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include <stdbool.h>
#include <stdint.h>
// optional include of UWB testing
#ifdef CONFIG_DEMO_TEST_UWB
#include "uwb_port.h"
#endif

// address definitions
#define IMU_ADDR_A 0x18
#define IMU_ADDR_B 0x19
#define IMU_REG 0x13
#define IMU_VALUE 0x86
static const char *TAG = "tag_test";

static bool read_imu_id(i2c_master_bus_handle_t bus, uint8_t addr, uint8_t *id)
{
    // configure IMU I2C communication
    i2c_device_config_t config = 
    { 
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .dev_addr = addr,
        .scl_speed_hz = 100000
    };

    i2c_master_dev_handle_t device;
    if(i2c_master_bus_add_device(bus, &config, &device) != ESP_OK)
        return false;
    uint8_t reg = IMU_REG; // IMU register
    esp_err_t result = i2c_master_transmit_receive(device, &reg, 1, id, 1, 100);
    i2c_master_bus_rm_device(device);
    return result == ESP_OK; // successful I2C setup
}

void app_main(void)
{
    gpio_reset_pin(CONFIG_DEMO_TAG_LED_GPIO);
    gpio_set_direction(CONFIG_DEMO_TAG_LED_GPIO, GPIO_MODE_OUTPUT);
    ESP_LOGI(TAG, "LED should toggle 3 times");
    for (int i = 0; i < 3; i++ )
    {
        // toggle on
        gpio_set_level(CONFIG_DEMO_TAG_LED_GPIO, 1);
        vTaskDelay(pdMS_TO_TICKS(300));
        //toggle off
        gpio_set_level(CONFIG_DEMO_TAG_LED_GPIO, 0);
        vTaskDelay(pdMS_TO_TICKS(300));
    } // end after 3 iterations

    i2c_master_bus_config_t config
    {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = CONFIG_DEMO_I2C_SDA_GPIO, // declared in menuconfig
        .scl_io_num = CONFIG_DEMO_I2C_SCL_GPIO, // declared in menuconfig
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true // pull up resistors enabled
    };

    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&config, &bus));
    uint8_t id = 0;
    bool found = read_imu_id(bus, IMU_ADDR_A, &id) || read_imu_id(bus, IMU_ADDR_B, &id); // flag for identifying IMU connection
    if (found && id == IMU_VALUE)
        ESP_LOGI(TAG,"FXLS8974CF Id = 0x%02X", id); // confirmation
    else
        ESP_LOGE(TAG, "FXLS8974CF missing or different ID read: 0x%02X", id);
    ESP_ERROR_CHECK(i2c_del_master_bus(bus));

    #ifdef CONFIG_DEMO_TEST_UWB
        if (uwb_init())
            ESP_LOGI(TAG, "UWB port initiated")
        else
            ESP_LOGE(TAG, "UWB skipped, Add DWM3000 port and enable DEMO_TEST_UWB"); // ranging will not occur/attempt if DWM3000
    #endif
}
