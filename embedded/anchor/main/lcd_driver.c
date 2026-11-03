/*
  lcd_driver.c summary: character LCD driver w/ expander writes, HD44780 4-bit initialization, bounded row writes, and errors.
                        - expander converts each I2C byte into electrical signals for LCD
                        - LCD controller operated in 4-bit mode, each 8-bit command/character sent as two 4-bit transfers
                        - driver writes to the display but does not read from it
                        - driver uses fixed delays instead of checking LCD's busy flag. 
  Hardware: ESP-IDF esp_driver_i2c master device handle, module default address 0x27, 16 columns × 2 rows.
  Decisions: RW low, no display-side reads, I2C ACK/errors propagate, controller startup/command timing w/ waits
  Sources: - ESP-IDF I2C https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/i2c.html
           - DIYables LCD https://diyables.io/products/lcd-i2c-16x2 
           - DIYables protocol reference https://github.com/DIYables/DIYables-LCD-I2C/blob/main/src/DIYables_LCD_I2C.h
           - HD44780 datasheet https://cdn-shop.adafruit.com/datasheets/HD44780.pdf
           
 */
#include "lcd_driver.h" // driver types, configuration, function declarations
#include <string.h> // memset() and strnlen()
#include "esp_rom_sys.h" // esp_rom_delay_us() (short delay)
#include "freertos/FreeRTOS.h" // FreeRTOS timing definitions
#include "freertos/task.h" // vTaskDelay(), pdMS_TO_TICKS()

// initial LCD definitions based on ESP-IDF and LCD1602
// LCD display dimensions
#define LCD_COLUMNS 16 
#define LCD_ROWS 2

// HD47780 instruction codes
#define LCD_CMD_CLEAR 0x01 // clear display and move cursor to first cell
#define LCD_CMD_ENTRY_MODE 0x06 // move cursor forward after entry
#define LCD_CMD_DISPLAY_ON 0x0C // turn display on
#define LCD_CMD_FUNCTION_SET 0x28 // 4-bit interface, 2-line mode, 5x8 char font
#define LCD_CMD_SET_DDRAM 0x80 // select display poisition

/*
  send one output byte to I2C GPIO expander
  byte = signal levels for the LCD pins connected to expander
  backlight bit = callers do not need to add it per write
*/
static esp_err_t expander_write(lcd1602_t *lcd, uint8_t value)
{
    // reject an absent driver object or LCD w/o registered I2C
    if (lcd == NULL || lcd->device == NULL) 
        return ESP_ERR_INVALID_STATE;
    // preserve requested output bits, add backlight bit when enabled
    const uint8_t output = value | (lcd->backlight_on ? lcd->config.backlight_mask : 0); // send one byte to expander,wait up to timeout
    return i2c_master_transmit(lcd->device, &output, 1, lcd->config.timeout_ms);
}

/*
  pulse LCD E signal
  LCD reads data and control signals when E high to low
  function raises E briefly then lowers
*/
static esp_err_t pulse_enable(lcd1602_t *lcd, uint8_t value)
{
    // write signals when E high
    esp_err_t err = expander_write(lcd, value | lcd->config.enable_mask);
    // stop if I2C write failed
    if (err != ESP_OK) 
        return err;
    esp_rom_delay_us(1); // keep E high 1 us for LCD todetect
    // clear E bit for high to low transition
    err = expander_write(lcd, value & (uint8_t)~lcd->config.enable_mask);
    // stop if I2C failure
    if (err != ESP_OK) 
        return err;
    // delay for data processing
    esp_rom_delay_us(50);
    return ESP_OK;
}

/*
    - Send one 4-bit nibble to LCD
    - LCD data pins use upper four bits of expander output
    - 'data' argument selects whether bits represent char (true) or
      instruction (false)
 */
static esp_err_t write_nibble(lcd1602_t *lcd, uint8_t nibble, bool data)
{
    // keep upper four bits
    // connected to LCD D4-D7 pins
    uint8_t output = nibble & 0xF0;
    // RS high = char data, RS low = command
    if (data) 
        output |= lcd->config.rs_mask;
    // RW low = select writes from ESP32 to LCD
    // since LCD reads excluded, only waits no flag used
    output &= (uint8_t)~lcd->config.rw_mask;
    // nibble and control signals on expander pins
    esp_err_t err = expander_write(lcd, output);
    // if write worked, pulse E so nibble accepted
    return err == ESP_OK ? pulse_enable(lcd, output) : err;
}

/*
   send complete 8-bit command/character after nibble
   4-bit mode, LCD expects high nibble first then low nibble
 */
static esp_err_t send_byte(lcd1602_t *lcd, uint8_t value, bool data)
{
    // bits 7 to 4
    esp_err_t err = write_nibble(lcd, value & 0xF0, data);
    // verify okay before moving on
    if (err != ESP_OK) 
        return err;
    // shift bits 3 to 0 into upper half, then send
    return write_nibble(lcd, (uint8_t)(value << 4), data);
}

// send an LCD instruction then wait for execution
static esp_err_t send_command(lcd1602_t *lcd, uint8_t command)
{
    // verify false = command not character
    esp_err_t err = send_byte(lcd, command, false);
    // clear and return if longer than wanted (2000)
    // wait only if successful sending command
    if (err == ESP_OK) 
        esp_rom_delay_us(command == LCD_CMD_CLEAR || command == 0x02 ? 2000 : 50);
    return err;
}

// function to write row of text with spaces in between
static esp_err_t write_line(lcd1602_t *lcd, uint8_t row, const char *text)
{
    // select first char position of desired row
    // row 0 = 0x00 start, row 1 = 0x01 start
    esp_err_t err = send_command(lcd, LCD_CMD_SET_DDRAM | (row == 0 ? 0x00 : 0x40));
    // stop if unable to select row
    if (err != ESP_OK) 
        return err;
    // write 16 cells so old replaced with new text
    for (size_t col = 0; col < LCD_COLUMNS; ++col) 
    {
        // null text pointer or position beyond text becomes space
        const unsigned char ch = text != NULL && col < strnlen(text, LCD_COLUMNS) ? (unsigned char)text[col] : ' ';
        // ASCII bounds, make sure no weird characters/issues
        const uint8_t safe_char = ch >= 0x20 && ch <= 0x7E ? ch : '?';
        
        // true means char data
        err = send_byte(lcd, safe_char, true);

        // stop if I2C/LCD write error
        if (err != ESP_OK) 
            return err;
    }
    return ESP_OK;
}

/*
  register LCD I2C expander, initialize LCD controller
  caller provides 
  - existing I2C bus
  - expander pin/address settings
  - storage for the driver state
*/
esp_err_t lcd1602_init(i2c_master_bus_handle_t bus, const lcd1602_config_t *config, lcd1602_t *lcd)
{
    // check required LCD configuration values before use
    // I2C device addresses 7-bit, masks must ID needed pins
    if (bus == NULL || config == NULL || lcd == NULL ||
        config->address > 0x7F || config->rs_mask == 0 || config->enable_mask == 0 ||
        config->clock_hz == 0 || config->timeout_ms <= 0) 
            return ESP_ERR_INVALID_ARG;

    // reset driver state, fields start from known values
    memset(lcd, 0, sizeof(*lcd));

    // copy configuration into driver object
    // driver object available after function returns
    lcd->config = *config;

    // expander is 7-bit addressed I2C
    i2c_device_config_t device_config = 
    {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = config->address,
        .scl_speed_hz = config->clock_hz,
    };

    // add expander to I2C bus and save handle
    esp_err_t err = i2c_master_bus_add_device(bus, &device_config, &lcd->device);
    
    // stop initialization if I2C couldn't be registered
    if (err != ESP_OK) 
        return err;

    // display needs power-up interval before 4-bit sync
    vTaskDelay(pdMS_TO_TICKS(50));

    // start w/ all outputs low, wait briefly
    err = expander_write(lcd, 0);

    // send first 0x3 nibble, starts 8-bit startup sync
    if (err == ESP_OK) 
    {
        vTaskDelay(pdMS_TO_TICKS(5));
        err = write_nibble(lcd, 0x30, false);
    }
    if (err == ESP_OK) 
    { 
        // wait before second sync nibble
        esp_rom_delay_us(4500); 
        err = write_nibble(lcd, 0x30, false); 
    }
    if (err == ESP_OK) 
    { 
        // send third sync nibble
        esp_rom_delay_us(4500); 
        err = write_nibble(lcd, 0x30, false); 
    }
    if (err == ESP_OK) 
    { 
        // switch controller into 4-bit communication
        esp_rom_delay_us(150); 
        err = write_nibble(lcd, 0x20, false); 
    }
    // configure 4-bit mode, 2 rows, standard 5x8 font
    if (err == ESP_OK) 
        err = send_command(lcd, LCD_CMD_FUNCTION_SET);

    // turn off display when clearing and configuring
    if (err == ESP_OK) 
        err = send_command(lcd, 0x08);
    
    // clear all cells and return cursor to first position
    if (err == ESP_OK) 
        err = send_command(lcd, LCD_CMD_CLEAR);
    
    // set cursor forward after each entry
    if (err == ESP_OK) 
        err = send_command(lcd, LCD_CMD_ENTRY_MODE);
    
    // display on, cursor and blinking disabled
    if (err == ESP_OK) 
        err = send_command(lcd, LCD_CMD_DISPLAY_ON);
    
    // if any failure during initialization transfer, release I2C handle
    if (err != ESP_OK) 
    {
        (void)i2c_master_bus_rm_device(lcd->device);
        lcd->device = NULL;
        return err;
    }

    // only mark initialized after all steps succeed
    lcd->initialized = true;
    return ESP_OK;
}

// replace text for both rows
esp_err_t lcd1602_show_status(lcd1602_t *lcd, const char *line1, const char *line2)
{
    // reject anything before initialization success
    if (lcd == NULL || !lcd->initialized) 
        return ESP_ERR_INVALID_STATE;
    
    // row 0 written first then row 1
    esp_err_t err = write_line(lcd, 0, line1);
    return err == ESP_OK ? write_line(lcd, 1, line2) : err;
}

// function to enable/diable backlight
esp_err_t lcd1602_set_backlight(lcd1602_t *lcd, bool enabled)
{
    // verify initialization
    if (lcd == NULL || !lcd->initialized) 
        return ESP_ERR_INVALID_STATE;

    // save new setting
    lcd->backlight_on = enabled;

    // ignoring other signals while updating backlight output
    return expander_write(lcd, 0);
}

// remove LCD expander from I2C bus, invalidate driver state
esp_err_t lcd1602_deinit(lcd1602_t *lcd)
{
    // reject caller errors
    if (lcd == NULL) 
        return ESP_ERR_INVALID_ARG;
    
    // if no registered device, cleanup complete
    if (lcd->device == NULL) 
        return ESP_OK;
    
    // remove handle from bus
    esp_err_t err = i2c_master_bus_rm_device(lcd->device);

    // clear states so handle doesn't reuse them
    lcd->device = NULL;
    lcd->initialized = false;

    // return any errors caught
    return err;
}