#include "hrr.h"
#include "esp_log.h"

const char *HRRTAG = "HRR_I2C";
const int HEART_RATE_MIN = 60;
const int HEART_RATE_MAX = 100;

#define HRR_I2C_NUM         I2C_NUM_0
#define HRR_I2C_ADDRESS     0x22
#define HRR_TIMEOUT_MS      1000

esp_err_t i2c_master_bus_config_port2(void) {
    return ESP_OK;
}

uint8_t get_hrr_value(void) {
    uint8_t data = 0;
    esp_err_t ret = i2c_master_read_from_device(
        HRR_I2C_NUM,
        HRR_I2C_ADDRESS,
        &data,
        1,
        pdMS_TO_TICKS(HRR_TIMEOUT_MS)
    );

    if (ret != ESP_OK) {
        ESP_LOGE(HRRTAG, "Failed to read from HRR chip: %s", esp_err_to_name(ret));
        return 0;
    }
    return data;
}
