#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

const int ADDRESS = 0x22;

typedef struct {
  pin_t pin_int;
  uint8_t reading;
  uint32_t threshold_attr;
} chip_state_t;

static bool on_i2c_connect(void *user_data, uint32_t address, bool connect);
static uint8_t on_i2c_read(void *user_data);
static bool on_i2c_write(void *user_data, uint8_t data);
static void on_i2c_disconnect(void *user_data);

const int HEART_RATE_MIN = 60;
const int HEART_RATE_MAX = 100;



void chip_init() {
  chip_state_t *chip = malloc(sizeof(chip_state_t));
  srand((unsigned int)get_sim_nanos()); 

  chip->pin_int = pin_init("SDA", OUTPUT);
  chip->reading = (rand() % (HEART_RATE_MAX - HEART_RATE_MIN + 1)) + HEART_RATE_MIN;

  const i2c_config_t i2c_config = {
    .user_data = chip,
    .address = ADDRESS,
    .scl = pin_init("SCL", INPUT),
    .sda = pin_init("SDA", INPUT),
    .connect = on_i2c_connect,
    .read = on_i2c_read,
    .write = on_i2c_write,
    .disconnect = on_i2c_disconnect, // Optional
  };
  i2c_init(&i2c_config);

  // This attribute can be edited by the user. It's defined in wokwi-custom-part.json:
  // chip->threshold_attr = attr_init("threshold", 127);

  // The following message will appear in the browser's DevTools console:
  printf("Hello from custom chip!\n");
}

bool on_i2c_connect(void *user_data, uint32_t address, bool connect) {
  return true; /* Ack */
}

uint8_t on_i2c_read(void *user_data) {
  chip_state_t *chip = user_data;
  chip->reading = (rand() % (HEART_RATE_MAX - HEART_RATE_MIN + 1)) + HEART_RATE_MIN;
  pin_write(chip->pin_int, LOW);
  pin_mode(chip->pin_int, OUTPUT);
  return chip->reading;
}

bool on_i2c_write(void *user_data, uint8_t data) {
  return true; // Ack
}

void on_i2c_disconnect(void *user_data) {
  // Do nothing
}