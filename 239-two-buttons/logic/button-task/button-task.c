#include "button-task.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "platform/platform.h"
#include "systime/systime.h"

typedef enum {
  RELEASED,
  PREPRESSED,
  PRESSED,
  PRERELEASED,
} button_state_t;

static button_state_t button_state[BUTTON_COUNT] = {0};
static uint64_t last_toggle_us[BUTTON_COUNT] = {0};
static uint64_t press_start_us[BUTTON_COUNT] = {0};
static uint32_t button_press_count[BUTTON_COUNT] = {0};

// о долгом нажатии сообщают один раз, пока кнопку держат
static bool long_reported[BUTTON_COUNT] = {0};

static button_handler_t press_handlers[BUTTON_COUNT] = {0};
static button_handler_t long_handlers[BUTTON_COUNT] = {0};

// подавление дребезга: уровень должен продержаться столько
static const uint64_t DEBOUNCE_US = 20000;
// порог долгого нажатия — 1 с
static const uint64_t LONG_PRESS_US = 1000000;

void button_task_init(button_id btn, button_handler_t on_press,
                      button_handler_t on_long_press) {
  press_handlers[btn] = on_press;
  long_handlers[btn] = on_long_press;
}

void button_task_handle(void) {
  uint64_t now_us = systime_us();

  for (int i = 0; i < BUTTON_COUNT; ++i) {
    uint32_t button_input = platform_button_read(i);

    switch (button_state[i]) {
      case RELEASED:
        if (button_input == 1) {
          button_state[i] = PREPRESSED;
          last_toggle_us[i] = now_us;
        }
        break;
      case PREPRESSED:
        if (now_us - last_toggle_us[i] >= DEBOUNCE_US) {
          if (button_input == 1) {
            button_press_count[i]++;
            press_start_us[i] = now_us;
            long_reported[i] = false;
            button_state[i] = PRESSED;
            // у кнопки без долгого действия о нажатии сообщают сразу
            if (long_handlers[i] == NULL && press_handlers[i] != NULL) {
              press_handlers[i]();
            }
          } else {
            button_state[i] = RELEASED;
          }
        }
        break;
      case PRESSED:
        // кнопку держат дольше порога — сообщить о долгом нажатии один раз
        if (button_input == 1 && !long_reported[i] &&
            long_handlers[i] != NULL &&
            now_us - press_start_us[i] >= LONG_PRESS_US) {
          long_reported[i] = true;
          long_handlers[i]();
        }
        if (button_input == 0) {
          button_state[i] = PRERELEASED;
          last_toggle_us[i] = now_us;
        }
        break;
      case PRERELEASED:
        if (now_us - last_toggle_us[i] >= DEBOUNCE_US) {
          if (button_input == 0) {
            button_state[i] = RELEASED;
            // о коротком нажатии сообщают при отпускании, если долгого не было
            if (long_handlers[i] != NULL && !long_reported[i] &&
                press_handlers[i] != NULL) {
              press_handlers[i]();
            }
          } else {
            button_state[i] = PRESSED;
          }
        }
        break;
    }
  }
}

bool button_task_is_pressed(button_id btn) {
  return button_state[btn] == PRESSED;
}

uint32_t button_task_get_press_count(button_id btn) {
  return button_press_count[btn];
}
