/*
    Main loop: range -> send -> handle blink request
    Sources:
    - https://docs.espressif.com/projects/esp-protocols/esp_websocket_client/docs/latest/index.html
    - https://forum.qorvo.com/uploads/short-url/xD3TlXKvkujjdUaJWXv2b4E7GQN.pdf
*/

#include "anchor_ws_client.h"
#include "demo_wifi.h"
#include "uwb_port.h" // includes UWB driver
#include "esp_log.h"

#define TAG_ID 1
static const char *TAG = "anchor";

void app_main(void)
{
    ESP_ERROR_CHECK(demo_wifi_start());
    ESP_ERROR_CHECK(uwb_init());
    ESP_ERROR_CHECK(anchor_ws_start("ws://" CONFIG_DEMO_APP_HOST ":3000"));
    ESP_LOGI(TAG, "Anchor ready for tag");
    
    while(true)
    {
        tag_range_t range;
        if (uwb_anchor_wait_for_range(&range, 20) && range.tag_id == TAG_ID)
            anchor_ws_send_range(range.meters);
        anchor_blink_t request;
        if (anchor_ws_take_blink(&request, 1))
        {
            blink_command_t command =
            {
                .tag_id = TAG_ID,
                .seconds = request.seconds
            };
            if(uwb_anchor_blink(&command,5000)) // verify LED
                anchor_ws_send_blink_ack();
        }
    }
}