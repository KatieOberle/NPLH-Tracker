/*
    Starter program to handle ws client / JSON contracts
    Sources:
    - https://docs.espressif.com/projects/esp-protocols/esp_websocket_client/docs/latest/index.html
    - https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/api-reference/system/freertos_idf.html
*/

#include "anchor_ws_client.h"
#include "esp_websocket_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static esp_websocket_client_handle_t client;
static QueueHandle_t blink_queue;

static void websocket_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    esp_websocket_event_data_t *event = data;

    if(id == WEBSOCKET_EVENT_CONNECTED)
    {
        const char hello[] = "{\"role\":\"anchor\"}";
        esp_websocket_client_send_text(client, hello, sizeof(hello) - 1, pdMS_TO_TICKS(1000));
        printf("WebSocket connected to anchor\n")
    }
}