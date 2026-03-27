#ifndef ERROR_LED_H
#define ERROR_LED_H

#include <stdbool.h>
#include "driver/gpio.h"

#define LED_GPIO  GPIO_NUM_2

typedef enum {
  ERROR_NONE               = 0,
  ERROR_MODEM_SETUP        = (1 << 0),
  ERROR_PPP_NO_IP          = (1 << 1),
  ERROR_INTERNET           = (1 << 2),
  ERROR_MQTT               = (1 << 3),
  ERROR_STANDBY            = (1 << 4),
  ERROR_SD_CARD            = (1 << 5),
} error_code_t;

void status_led_init(void);
void led_error_set(error_code_t error);
void led_error_clear(error_code_t error);

#endif