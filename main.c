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

// read only
extern const char *TAG;
const char *STABLE = "Stable";
const char *WARNING = "Warning";
const char *DANGER = "Danger!!!";

// semaphore for manipulating state
SemaphoreHandle_t xSemaphore;

// to be written/read from 
volatile short state = 0;

void vWriteToLCDTask(void * pvParameters);
void vHeartMonitorReader(void * pvParameters);

void app_main() {

  xSemaphore = xSemaphoreCreateMutex();
  if (xSemaphore == NULL) {
      ESP_LOGE(TAG, "Failed to create mutex");
      // Handle error
  }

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
  xHRReturned = xTaskCreate(
                  vHeartMonitorReader,       /* Function that implements the task. */
                  "ReadHeartRateMonitor",          /* Text name for the task. */
                  3072,      /* Stack size in words, not bytes. */
                  ( void * ) 1,    /* Parameter passed into the task. */
                  3,/* Priority at which the task is created. */
                  &xHRHandle );      /* Used to pass out the created task's handle. */
}

// TODO: finish this task, have it read from a variable that is volatile 
// writing to LCD
void vWriteToLCDTask(void * pvParameters){
    char buffer[32];
    
    while (1) {
        char *message = STABLE;

        // Clear display
        lcd_clear();
        
        // First line
        lcd_set_cursor(0, 0);
        lcd_print_string("Status");
        
        // Second line 
        lcd_set_cursor(1, 0);

        switch(state){
          case 0:
          message = STABLE;
          break;
          case 1:
          message = WARNING;
          break;
          case 2:
          message = DANGER;
          break;
          default:
          message = STABLE;
          break;
        }

        snprintf(buffer, sizeof(buffer), "%s", message);

        lcd_print_string(buffer);
        
        vTaskDelay(pdMS_TO_TICKS(2000));        
    }
}

// TODO: instead of polling have interrupt instead

// monitoring heart-rate-reader
void vHeartMonitorReader(void * pvParameters){

  while(1){
    // monitor heart rate readings
    if (xSemaphoreTake(xSemaphore, portMAX_DELAY) == pdTRUE) {
            
            /* --- CRITICAL SECTION START --- */
            // Safely read, modify, and write to the shared variable
            state = (state + 1) % 3;
            /* --- CRITICAL SECTION END ----- */
            
            // 4. Always give the mutex back when finished
            xSemaphoreGive(xSemaphore);
    }

     vTaskDelay(pdMS_TO_TICKS(2000)); 
    
  }
}