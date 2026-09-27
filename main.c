#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

// Imported from https://wokwi.com/projects/434485568260881409 for writing to LCD
// TODO: move to own file for cleanliness 
/**********************************************************************/
static const char *TAG = "LCD_I2C_EXAMPLE";

// I2C configuration
#define I2C_MASTER_SCL_IO           22    // GPIO number for I2C master clock
#define I2C_MASTER_SDA_IO           21    // GPIO number for I2C master data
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
static esp_err_t lcd_write_i2c(uint8_t data) {
    return i2c_master_write_to_device(I2C_MASTER_NUM, LCD_I2C_ADDRESS, 
                                      &data, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

// Write 4 bits to LCD
static esp_err_t lcd_write_4bits(uint8_t data) {
    uint8_t buf = data | LCD_BACKLIGHT;
    esp_err_t ret;
    
    // Write data with enable high
    ret = lcd_write_i2c(buf | LCD_ENABLE);
    if (ret != ESP_OK) return ret;
    
    vTaskDelay(pdMS_TO_TICKS(1)); // Enable pulse width
    
    // Write data with enable low
    ret = lcd_write_i2c(buf & ~LCD_ENABLE);
    if (ret != ESP_OK) return ret;
    
    vTaskDelay(pdMS_TO_TICKS(1)); // Commands need > 37us to settle
    
    return ESP_OK;
}

// Write 8 bits to LCD (as two 4-bit operations)
static esp_err_t lcd_write_8bits(uint8_t data, uint8_t mode) {
    uint8_t high_nibble = (data & 0xF0) | mode;
    uint8_t low_nibble = ((data << 4) & 0xF0) | mode;
    
    esp_err_t ret = lcd_write_4bits(high_nibble);
    if (ret != ESP_OK) return ret;
    
    return lcd_write_4bits(low_nibble);
}

// Send command to LCD
static esp_err_t lcd_send_command(uint8_t cmd) {
    return lcd_write_8bits(cmd, 0); // RS = 0 for command
}

// Send data to LCD
static esp_err_t lcd_send_data(uint8_t data) {
    return lcd_write_8bits(data, LCD_REGISTER_SELECT); // RS = 1 for data
}

// Initialize I2C master
static esp_err_t i2c_master_init() {
    int i2c_master_port = I2C_MASTER_NUM;
    
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    
    esp_err_t err = i2c_param_config(i2c_master_port, &conf);
    if (err != ESP_OK) {
        return err;
    }
    
    return i2c_driver_install(i2c_master_port, conf.mode, 
                             I2C_MASTER_RX_BUF_DISABLE, I2C_MASTER_TX_BUF_DISABLE, 0);
}

// Initialize LCD
static esp_err_t lcd_init() {
    esp_err_t ret;
    
    // Wait for LCD to power up
    vTaskDelay(pdMS_TO_TICKS(50));
    
    // Initialize in 4-bit mode
    // Send 0x03 three times to ensure 8-bit mode is cleared
    ret = lcd_write_4bits(0x30);
    if (ret != ESP_OK) return ret;
    vTaskDelay(pdMS_TO_TICKS(5));
    
    ret = lcd_write_4bits(0x30);
    if (ret != ESP_OK) return ret;
    vTaskDelay(pdMS_TO_TICKS(1));
    
    ret = lcd_write_4bits(0x30);
    if (ret != ESP_OK) return ret;
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Switch to 4-bit mode
    ret = lcd_write_4bits(0x20);
    if (ret != ESP_OK) return ret;
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Function set: 4-bit mode, 2 lines, 5x8 font
    ret = lcd_send_command(LCD_CMD_FUNCTION_SET | LCD_4BIT_MODE | LCD_2LINE | LCD_5x8DOTS);
    if (ret != ESP_OK) return ret;
    
    // Display control: display on, cursor off, blink off
    ret = lcd_send_command(LCD_CMD_DISPLAY_CONTROL | LCD_DISPLAY_ON | LCD_CURSOR_OFF | LCD_BLINK_OFF);
    if (ret != ESP_OK) return ret;
    
    // Clear display
    ret = lcd_send_command(LCD_CMD_CLEAR_DISPLAY);
    if (ret != ESP_OK) return ret;
    vTaskDelay(pdMS_TO_TICKS(2)); // Clear command takes longer
    
    // Entry mode: cursor moves right, no shift
    ret = lcd_send_command(LCD_CMD_ENTRY_MODE_SET | LCD_ENTRY_LEFT | LCD_ENTRY_SHIFT_DECREMENT);
    if (ret != ESP_OK) return ret;
    
    return ESP_OK;
}

// Set cursor position
static esp_err_t lcd_set_cursor(uint8_t row, uint8_t col) {
    uint8_t row_offsets[] = {0x00, 0x40}; // Row 0 starts at 0x00, Row 1 starts at 0x40
    
    if (row >= LCD_ROWS) {
        row = LCD_ROWS - 1;
    }
    if (col >= LCD_COLS) {
        col = LCD_COLS - 1;
    }
    
    return lcd_send_command(LCD_CMD_SET_DDRAM_ADDR | (col + row_offsets[row]));
}

// Print string to LCD
static esp_err_t lcd_print_string(const char* str) {
    esp_err_t ret = ESP_OK;
    
    while (*str && ret == ESP_OK) {
        ret = lcd_send_data(*str);
        str++;
    }
    
    return ret;
}

// Clear LCD display
static esp_err_t lcd_clear(void) {
    esp_err_t ret = lcd_send_command(LCD_CMD_CLEAR_DISPLAY);
    if (ret == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(2)); // Clear command takes longer
    }
    return ret;
}

// Demo task
static void lcd_demo_task(void *pvParameters) {
    int counter = 0;
    char buffer[32];
    
    while (1) {
        // Clear display
        lcd_clear();
        
        // First line
        lcd_set_cursor(0, 0);
        lcd_print_string("ESP32 LCD Demo");
        
        // Second line with counter
        lcd_set_cursor(1, 0);
        snprintf(buffer, sizeof(buffer), "Count: %d", counter);
        lcd_print_string(buffer);
        
        counter++;
        vTaskDelay(pdMS_TO_TICKS(2000));
        
        // Show different messages
        if (counter % 5 == 0) {
            lcd_clear();
            lcd_set_cursor(0, 0);
            lcd_print_string("Hello World!");
            lcd_set_cursor(1, 0);
            lcd_print_string("ESP-IDF & LCD");
            vTaskDelay(pdMS_TO_TICKS(2000));
        }
    }
}
/**********************************************************************/

void vWriteToLSDTask(void * pvParameters);
void vHeartMonitorReader(void * pvParameters);

void app_main() {
  // task creation
  BaseType_t xLCDReturned;
  BaseType_t xHRReturned;
  TaskHandle_t xLCDHandle = NULL;
  TaskHandle_t xHRHandle = NULL;

  /* Create the Write to LSD task, storing the handle. */
  xLCDReturned = xTaskCreate(
                  vWriteToLCDTask,       /* Function that implements the task. */
                  "WriteToLSD",          /* Text name for the task. */
                  8,      /* Stack size in words, not bytes. */
                  ( void * ) 1,    /* Parameter passed into the task. */
                  2,/* Priority at which the task is created. */
                  &xLSDHandle );      /* Used to pass out the created task's handle. */

  /* Create the HeartRateReading task, storing the handle. */
  xHRReturned = xTaskCreate(
                  vHeartMonitorReader,       /* Function that implements the task. */
                  "ReadHeartRateMonitor",          /* Text name for the task. */
                  8,      /* Stack size in words, not bytes. */
                  ( void * ) 1,    /* Parameter passed into the task. */
                  3,/* Priority at which the task is created. */
                  &xHRHandle );      /* Used to pass out the created task's handle. */
}

// TODO: finish this task, have it read from a variable that is volatile 
// writing to LSD
void vWriteToLCDTask(void * pvParameters){
  // clear display
  lcd_clear();
  // write all is clear
  // First line
  lcd_set_cursor(0, 0);
  lcd_print_string("All Good!");
  // wait for some
}

// monitoring heart-rate-reader
void vHeartMonitorReader(void * pvParameters){

}