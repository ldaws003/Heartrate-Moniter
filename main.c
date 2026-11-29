#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "lcd.h"
#include "hrr.h"
#include "driver/i2c.h"
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

// getting range
extern const int HEART_RATE_MIN;
extern const int HEART_RATE_MAX; 

// read only
extern const char *TAG;
extern const char *HRRTAG;

/*TODO: Make these consts*/
// TODO: take into account physical activity for modifying the ranges
// These assumes someone is at rest and is above the age of 18
char *STABLE = "Stable";
char *WARNING = "Warning";
char *DANGER = "Danger!!!";

// semaphore for manipulating state
SemaphoreHandle_t xSemaphore;

// to be written/read from 
volatile short state = 0;

// heart rate 
uint8_t HEART_RATE = 70; // initial number as to not set off warning
char HEART_RATE_READING[10];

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
  ESP_LOGI(TAG, "I2C port 0 initialized successfully");

  ESP_ERROR_CHECK(i2c_master_bus_config_port2());
  ESP_LOGI(HRRTAG, "I2C port 1 initialized successfully");
  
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

// TODO: change prinout to fit this format
/*
Status: STATUS
HR: NUM
*/
void vWriteToLCDTask(void * pvParameters){
    char buffer[32];
    
    while (1) {
      if (xSemaphoreTake(xSemaphore, portMAX_DELAY) == pdTRUE) {
        char *message = STABLE;

        // Clear display
        lcd_clear();
        
        // First line
        lcd_set_cursor(0, 0);
        lcd_print_string("Heart Rate:");
        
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

        /*remove after testing*/
        snprintf(HEART_RATE_READING, sizeof(HEART_RATE_READING), "%d", HEART_RATE);
        message = HEART_RATE_READING;
        /*remove above*/

        snprintf(buffer, sizeof(buffer), "%s", message);

        lcd_print_string(buffer);
        xSemaphoreGive(xSemaphore);
        }
        
        vTaskDelay(pdMS_TO_TICKS(2000));        
    }
}

void vHeartMonitorReader(void * pvParameters){

  while(1){
    // monitor heart rate readings
    if (xSemaphoreTake(xSemaphore, portMAX_DELAY) == pdTRUE) {
            
            /* --- CRITICAL SECTION START --- */
            // Safely read, modify, and write to the shared variable
            // state = (state + 1) % 3;
            uint8_t heart_rate = get_hrr_value();
            HEART_RATE = heart_rate;
            
            /* --- CRITICAL SECTION END ----- */
            
            // 4. Always give the mutex back when finished
            xSemaphoreGive(xSemaphore);
    }

     vTaskDelay(pdMS_TO_TICKS(2000)); 
    
  }
}