# Tag GPIO and I2C connections tested
idf_component_register(SRCS "main.c" INCLUDE_DIRS "." "../../../embedded" REQUIRES esp_driver_i2c esp_driver_gpio)