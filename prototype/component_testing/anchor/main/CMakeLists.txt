# Reuse shared WiFi/Websocket, only small testing
# program is for anchor ESP32
idf_component_register(SRCS "main.c" INCLUDE_DIRS "." REQUIRES embedded esp_driver_i2c)