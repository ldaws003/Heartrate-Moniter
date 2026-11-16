#include "lcd.h"

const char *TAG = "LCD_I2C_EXAMPLE";

// I2C write function for LCD
esp_err_t lcd_write_i2c(uint8_t data) {
    return i2c_master_write_to_device(I2C_MASTER_NUM, LCD_I2C_ADDRESS, 
                                      &data, 1, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

// Write 4 bits to LCD
esp_err_t lcd_write_4bits(uint8_t data) {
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
esp_err_t lcd_write_8bits(uint8_t data, uint8_t mode) {
    uint8_t high_nibble = (data & 0xF0) | mode;
    uint8_t low_nibble = ((data << 4) & 0xF0) | mode;
    
    esp_err_t ret = lcd_write_4bits(high_nibble);
    if (ret != ESP_OK) return ret;
    
    return lcd_write_4bits(low_nibble);
}

// Send command to LCD
esp_err_t lcd_send_command(uint8_t cmd) {
    return lcd_write_8bits(cmd, 0); // RS = 0 for command
}

// Send data to LCD
esp_err_t lcd_send_data(uint8_t data) {
    return lcd_write_8bits(data, LCD_REGISTER_SELECT); // RS = 1 for data
}

// Initialize I2C master
esp_err_t i2c_master_init() {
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
esp_err_t lcd_init() {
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
esp_err_t lcd_set_cursor(uint8_t row, uint8_t col) {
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
esp_err_t lcd_print_string(const char* str) {
    esp_err_t ret = ESP_OK;
    
    while (*str && ret == ESP_OK) {
        ret = lcd_send_data(*str);
        str++;
    }
    
    return ret;
}

// Clear LCD display
esp_err_t lcd_clear(void) {
    esp_err_t ret = lcd_send_command(LCD_CMD_CLEAR_DISPLAY);
    if (ret == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(2)); // Clear command takes longer
    }
    return ret;
}

// Demo task
void lcd_demo_task(void *pvParameters) {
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