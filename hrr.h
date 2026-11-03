#ifndef HRR_H
#define HRR_H

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/i2c_master.h"
#include "driver/i2c.h"

const char *HRRTAG = "I2C_2";

// ESP32-H2 supports I2C on any routable GPIO
#define I2C_MASTER_SDA_IO_2   11    // Choose an available GPIO
#define I2C_MASTER_SCL_IO_2   4    // Choose an available GPIO
#define I2C_MASTER_NUM_2      1    // I2C Port 1
#define I2C_MASTER_FREQ_HZ    100000 // I2C master clock frequency
#define I2C_MASTER_RX_BUF_DISABLE   0     // I2C master doesn't need buffer
#define I2C_MASTER_TX_BUF_DISABLE   0     // I2C master doesn't need buffer
#define I2C_MASTER_TIMEOUT_MS       1000

#define SLAVE_DEV_ADDR      0x22 // Example: MPU6050 address
#define SENSOR_REG_ADDR     0x3B // Example: Data register address


// legacy method for i2c set up
esp_err_t i2c_master_bus_config_port2() {
    int i2c_master_port = I2C_MASTER_NUM_2;
    
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO_2,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO_2,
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

//move the below code into main, put into hrr task, keep buffer as a global variable
uint8_t write_buffer[1]; // TODO, check if needed
uint8_t read_buffer[1]; // Allocate space for 2 bytes of data

esp_err_t i2c_read_from_hrr(){
  return i2c_master_read_from_device(I2C_MASTER_NUM_2, 
                                     SLAVE_DEV_ADDR, 
                                     read_buffer, 
                                     1, 
                                     I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);;
}

uint8_t get_hrr_value(){
  uint8_t val = 0;
  esp_err_t status = i2c_read_from_hrr();
  if(ESP_OK  != status){
    //TODO: put in error handling for all
  }
  val = read_buffer[0];
  return val;
}

//more modern set up, use legacy 
/*
esp_err_t i2c_master_bus_config_port2 (){
  i2c_master_bus_config_t bus_config = {
      .i2c_port = I2C_MASTER_NUM_2,
      .sda_io_num = I2C_MASTER_SDA_IO_2,
      .scl_io_num = I2C_MASTER_SCL_IO_2,
      .clk_source = I2C_CLK_SRC_DEFAULT,
      .glitch_ignore_cnt = 7,
      .flags.enable_internal_pullup = true, // Uses internal ~45k pull-ups (Good for Wokwi)
  };
  i2c_master_bus_handle_t bus_handle;
  ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus_handle));

  // 2. Add an I2C Device to the allocated Bus
  i2c_device_config_t dev_config = {
      .dev_addr_length = I2C_ADDR_BIT_LEN_7,
      .device_address = SLAVE_DEV_ADDR,
      .scl_speed_hz = 100000, // 100 kHz standard mode
  };
  i2c_master_dev_handle_t dev_handle;
  ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_config, &dev_handle));

  ESP_LOGI(HRRTAG, "I2C bus and device initialized successfully.");

}
*/

// need to rethink this
  // while (1) {
  //       /* 
  //        * 3. Read data from a register using transmit_receive:
  //        * This sends a START, writes the register address, issues a REPEATED START, 
  //        * reads back the specified amount of bytes, and concludes with a STOP.
  //        */
  //      esp_err_t ret = i2c_master_transmit_receive(
  //           dev_handle, 
  //           write_buffer, sizeof(write_buffer), 
  //           read_buffer, sizeof(read_buffer), 
  //           pdMS_TO_TICKS(1000)
  //       );

  //       if (ret == ESP_OK) {
  //           // Combine high and low byte if reading a 16-bit sensor register
  //           int16_t raw_value = (read_buffer[0] << 8) | read_buffer[1];
  //           ESP_LOGI(HRRTAG, "Read Success! Raw Data: 0x%04X (%d)", raw_value, raw_value);
  //       } else {
  //           ESP_LOGE(HRRTAG, "I2C Read Failed: %s", esp_err_to_name(ret));
  //       }

  //       vTaskDelay(pdMS_TO_TICKS(500));
  //   }

#endif