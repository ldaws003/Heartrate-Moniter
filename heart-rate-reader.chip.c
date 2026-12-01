#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

const int ADDRESS = 0x22;


typedef struct {
  uint8_t reading;
  uint32_t threshold_attr;
  uint8_t heart_rate_state;
  uint8_t number_of_readings;
} chip_state_t;

static bool on_i2c_connect(void *user_data, uint32_t address, bool connect);
static uint8_t on_i2c_read(void *user_data);
static bool on_i2c_write(void *user_data, uint8_t data);
static void on_i2c_disconnect(void *user_data);

//after 20 readings set number of readings to 0 and pick a random state
#define REVERT_NUMBER_OF_READINGS 20

// ranges for heart rate state
#define LOWEST_STATE 0
#define HIGHEST_STATE 4

// Normal Ranges
const uint8_t HEART_RATE_MIN = 60;
const uint8_t HEART_RATE_MAX = 100;

// Low Warning ranges
const uint8_t HEART_RATE_LOW_MIN_W = 40;
const uint8_t HEART_RATE_LOW_MAX_W = 60;

// Low Danger ranges
const uint8_t HEART_RATE_LOW_MIN_D = 0;
const uint8_t HEART_RATE_LOW_MAX_D = 39;

// High Warning ranges
const uint8_t HEART_RATE_HIGH_MIN_W = 100;
const uint8_t HEART_RATE_HIGH_MAX_W = 120;

// High Danger ranges
const uint8_t HEART_RATE_HIGH_MIN_D = 121;
const uint8_t HEART_RATE_HIGH_MAX_D = 160;

const uint8_t STABLE_CHIP = 0;
const uint8_t WARNING_CHIP_LOW = 1;
const uint8_t WARNING_CHIP_HIGH = 2;
const uint8_t CRITICAL_CHIP_LOW = 3;
const uint8_t CRITICAL_CHIP_HIGH = 4;

static inline uint8_t get_random_in_range(uint8_t max, uint8_t min);

uint8_t random_reading(uint8_t state);

void chip_init() {
  chip_state_t *chip = malloc(sizeof(chip_state_t));
  srand((unsigned int)get_sim_nanos());
  chip->heart_rate_state = STABLE_CHIP;
  chip->number_of_readings = 1;

  chip->reading = random_reading(chip->heart_rate_state);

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
  printf("I2C connect: addr=0x%02x, connect=%d\n", address, connect);
  return true; /* Ack */
}

uint8_t on_i2c_read(void *user_data) {
  chip_state_t *chip = user_data;
  int reading = 0;

  chip->reading = random_reading(chip->heart_rate_state);
  chip->number_of_readings = (chip->number_of_readings + 1) % REVERT_NUMBER_OF_READINGS;

  // set to random state whenever number_of_readings is 0
  if(chip->number_of_readings == 0){
    chip->heart_rate_state = get_random_in_range(HIGHEST_STATE, LOWEST_STATE);
  }

  return chip->reading;
}

bool on_i2c_write(void *user_data, uint8_t data) {
  return true; // Ack
}

void on_i2c_disconnect(void *user_data) {
  // Do nothing
}

static inline uint8_t get_random_in_range(uint8_t max, uint8_t min){
  return (rand() % (max - min + 1)) + min;
}

uint8_t random_reading(uint8_t state){
  switch(state){
    case 0:
      return get_random_in_range(HEART_RATE_MAX, HEART_RATE_MIN);
    case 1:
      return get_random_in_range(HEART_RATE_LOW_MAX_W, HEART_RATE_LOW_MIN_W);
    case 2:
      return get_random_in_range(HEART_RATE_HIGH_MAX_W, HEART_RATE_HIGH_MIN_W);
    case 3:
      return get_random_in_range(HEART_RATE_LOW_MAX_D, HEART_RATE_LOW_MIN_D);
    case 4:
      return get_random_in_range(HEART_RATE_HIGH_MAX_D, HEART_RATE_HIGH_MIN_D);
    default:
      return get_random_in_range(HEART_RATE_MAX, HEART_RATE_MIN);
  }
}