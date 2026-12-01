#ifndef HRR_H
#define HRR_H

#include "driver/i2c.h"
#include "esp_err.h"

extern const char *HRRTAG;
extern const uint8_t HEART_RATE_MIN;
extern const uint8_t HEART_RATE_MAX;

// Low Warning ranges
extern const uint8_t HEART_RATE_LOW_MIN_W;
extern const uint8_t HEART_RATE_LOW_MAX_W;

// Low Danger ranges
extern const uint8_t HEART_RATE_LOW_MIN_D;
extern const uint8_t HEART_RATE_LOW_MAX_D;

// High Warning ranges
extern const uint8_t HEART_RATE_HIGH_MIN_W;
extern const uint8_t HEART_RATE_HIGH_MAX_W;

// High Danger ranges
extern const uint8_t HEART_RATE_HIGH_MIN_D;
extern const uint8_t HEART_RATE_HIGH_MAX_D;

esp_err_t i2c_master_bus_config_port2(void);
uint8_t get_hrr_value(void);

#endif
