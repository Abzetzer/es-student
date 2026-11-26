#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "platform/platform.h"

// функция, которой задача кнопки сообщает о событии нажатия
typedef void (*button_handler_t)(void);

// btn — кнопка, on_press — короткое нажатие, on_long_press — долгое;
// NULL вместо on_long_press значит, что у кнопки долгого нажатия нет
void button_task_init(button_id btn, button_handler_t on_press,
                      button_handler_t on_long_press);

void button_task_handle(void);

bool button_task_is_pressed(button_id btn);

uint32_t button_task_get_press_count(button_id btn);
