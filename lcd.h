#ifndef LCD_H
#define LCD_H

#include <stdio.h>
#include <string.h>
#include "driver/i2c.h"
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

// I2C configuration
#define I2C_MASTER_SCL_IO           4    // GPIO number for I2C master clock
#define I2C_MASTER_SDA_IO           14    // GPIO number for I2C master data
#define I2C_MASTER_NUM              0     // I2C master i2c port number
#define I2C_MASTER_FREQ_HZ          100000 // I2C master clock frequency
#define I2C_MASTER_TX_BUF_DISABLE   0     // I2C master doesn't need buffer
#define I2C_MASTER_RX_BUF_DISABLE   0     // I2C master doesn't need buffer
#define I2C_MASTER_TIMEOUT_MS       1000

// LCD configuration
#define LCD_I2C_ADDRESS             0x27  // Common I2C address for PCF8574 I2C backpack
#define LCD_ROWS                    2     // Number of rows
#define LCD_COLS                    16    // Number of columns

// LCD Commands (HD44780 compatible)
#define LCD_CMD_CLEAR_DISPLAY       0x01
#define LCD_CMD_RETURN_HOME         0x02
#define LCD_CMD_ENTRY_MODE_SET      0x04
#define LCD_CMD_DISPLAY_CONTROL     0x08
#define LCD_CMD_CURSOR_SHIFT        0x10
#define LCD_CMD_FUNCTION_SET        0x20
#define LCD_CMD_SET_CGRAM_ADDR      0x40
#define LCD_CMD_SET_DDRAM_ADDR      0x80

// Entry mode flags
#define LCD_ENTRY_RIGHT             0x00
#define LCD_ENTRY_LEFT              0x02
#define LCD_ENTRY_SHIFT_INCREMENT   0x01
#define LCD_ENTRY_SHIFT_DECREMENT   0x00

// Display control flags
#define LCD_DISPLAY_ON              0x04
#define LCD_DISPLAY_OFF             0x00
#define LCD_CURSOR_ON               0x02
#define LCD_CURSOR_OFF              0x00
#define LCD_BLINK_ON                0x01
#define LCD_BLINK_OFF               0x00

// Function set flags
#define LCD_8BIT_MODE               0x10
#define LCD_4BIT_MODE               0x00
#define LCD_2LINE                   0x08
#define LCD_1LINE                   0x00
#define LCD_5x10DOTS                0x04
#define LCD_5x8DOTS                 0x00

// PCF8574 I2C backpack bit mapping
#define LCD_BACKLIGHT               0x08
#define LCD_ENABLE                  0x04
#define LCD_READ_WRITE              0x02
#define LCD_REGISTER_SELECT         0x01

// I2C write function for LCD
esp_err_t lcd_write_i2c(uint8_t data);

// Write 4 bits to LCD
esp_err_t lcd_write_4bits(uint8_t data);

// Write 8 bits to LCD (as two 4-bit operations)
esp_err_t lcd_write_8bits(uint8_t data, uint8_t mode);

// Send command to LCD
esp_err_t lcd_send_command(uint8_t cmd);

// Send data to LCD
esp_err_t lcd_send_data(uint8_t data);

// Initialize I2C master
esp_err_t i2c_master_init();

// Initialize LCD
esp_err_t lcd_init();

// Set cursor position
esp_err_t lcd_set_cursor(uint8_t row, uint8_t col);

// Print string to LCD
esp_err_t lcd_print_string(const char* str);

// Clear LCD display
esp_err_t lcd_clear(void);

// Demo task
void lcd_demo_task(void *pvParameters);

#endif