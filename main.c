#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lcd.h"
#include "driver/i2c.h"
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

extern const char *TAG;

void vWriteToLCDTask(void * pvParameters);
void vHeartMonitorReader(void * pvParameters);

void app_main() {
  // task creation
  ESP_LOGI(TAG, "Starting LCD I2C example");
    
  // Initialize I2C
  ESP_ERROR_CHECK(i2c_master_init());
  ESP_LOGI(TAG, "I2C initialized successfully");
  
  // Initialize LCD
  ESP_ERROR_CHECK(lcd_init());
  ESP_LOGI(TAG, "LCD initialized successfully");

  BaseType_t xLCDReturned;
  BaseType_t xHRReturned;
  TaskHandle_t xLCDHandle = NULL;
  TaskHandle_t xHRHandle = NULL;

  /* Create the Write to LCD task, storing the handle. */
  xLCDReturned = xTaskCreate(
                  vWriteToLCDTask,       /* Function that implements the task. */
                  "WriteToLCD",          /* Text name for the task. */
                  3072,      /* Stack size in words, not bytes. */
                  ( void * ) 1,    /* Parameter passed into the task. */
                  2,/* Priority at which the task is created. */
                  &xLCDHandle );      /* Used to pass out the created task's handle. */

  /* Create the HeartRateReading task, storing the handle. */
  // xHRReturned = xTaskCreate(
  //                 vHeartMonitorReader,       /* Function that implements the task. */
  //                 "ReadHeartRateMonitor",          /* Text name for the task. */
  //                 12,      /* Stack size in words, not bytes. */
  //                 ( void * ) 1,    /* Parameter passed into the task. */
  //                 3,/* Priority at which the task is created. */
  //                 &xHRHandle );      /* Used to pass out the created task's handle. */
}

// TODO: finish this task, have it read from a variable that is volatile 
// writing to LCD
void vWriteToLCDTask(void * pvParameters){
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
            lcd_print_string("All is Good!");
            lcd_set_cursor(1, 0);
            lcd_print_string("ESP-IDF & LCD");
            vTaskDelay(pdMS_TO_TICKS(2000));
        }
    }
}

// monitoring heart-rate-reader
void vHeartMonitorReader(void * pvParameters){
  while(1){
    // monitor heart rate readings
  }
}