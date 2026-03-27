#include "status_led.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include <stdatomic.h>

// Bit pattern: MSB first, 1=ON 0=OFF, 200ms per step
typedef struct {
  uint16_t pattern;
  uint8_t  length;
} led_pattern_t;

// Patterns listed in priority order, matching error_code_t bit positions 0..5
static const led_pattern_t s_patterns[] = {
  {0b1010101000000000, 12},  // ERROR_MODEM_SETUP:        . - . - . - - - - - - -
  {0b1010100000000000, 10},  // ERROR_PPP_NO_IP:          . - . - . - - - - -
  {0b1010000000000000,  8},  // ERROR_INTERNET:           . - . - - - - -
  {0b1000000000000000,  6},  // ERROR_MQTT:               . - - - - -
  {0b1001000000000000,  6},  // ERROR_STANDBY:            . - - . - -
  {0b1110000000000000,  6},  // ERROR_SD_CARD:            . . . - - -
};

static atomic_uint s_active_errors = 0;

static void IRAM_ATTR led_timer_cb(void *arg) {
  static uint8_t pos = 0;
  static uint16_t cur_pattern = 0;
  static uint8_t  cur_length  = 1;

  unsigned int errors = atomic_load(&s_active_errors);

  if (errors == ERROR_NONE) {
    gpio_set_level(LED_GPIO, 1);
    pos = 0;
    return;
  }

  // Reload pattern on every cycle start so status/error changes take effect promptly
  if (pos == 0) {
    // Find highest-priority active status/error
    for (int i = 0; i < (int)(sizeof(s_patterns) / sizeof(s_patterns[0])); i++) {
      if (errors & (1u << i)) {
        cur_pattern = s_patterns[i].pattern;
        cur_length  = s_patterns[i].length;
        break;
      }
    }
  }

  bool state = (cur_pattern & (1u << (15 - pos))) != 0;
  gpio_set_level(LED_GPIO, state);
  pos = (pos + 1) % cur_length;
}

void status_led_init(void) {
  gpio_config_t io = {
    .pin_bit_mask = (1ULL << LED_GPIO),
    .mode         = GPIO_MODE_OUTPUT,
    .pull_up_en   = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type    = GPIO_INTR_DISABLE,
  };
  gpio_config(&io);
  gpio_set_level(LED_GPIO, 1);

  const esp_timer_create_args_t timer_args = {
    .callback        = led_timer_cb,
    .arg             = NULL,
    .dispatch_method = ESP_TIMER_TASK,
    .name            = "led_timer",
  };
  esp_timer_handle_t timer;
  esp_timer_create(&timer_args, &timer);
  esp_timer_start_periodic(timer, 200 * 1000); // 200ms in microseconds
}

void led_error_set(error_code_t error) {
  atomic_fetch_or(&s_active_errors, (unsigned int)error);
}

void led_error_clear(error_code_t error) {
  atomic_fetch_and(&s_active_errors, ~(unsigned int)error);
}