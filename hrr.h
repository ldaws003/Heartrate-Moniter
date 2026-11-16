#ifndef HRR_H
#define HRR_H

#include "driver/i2c.h"
#include "esp_err.h"

extern const char *HRRTAG;
extern const int HEART_RATE_MIN;
extern const int HEART_RATE_MAX;

esp_err_t i2c_master_bus_config_port2(void);
uint8_t get_hrr_value(void);

#endif
