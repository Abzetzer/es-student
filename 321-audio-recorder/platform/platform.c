#include "platform/platform.h"
#include "hardware/adc.h"
#include "hardware/gpio.h"

// вход АЦП: вывод GP26, канал 0
#define ADC_PIN 26
#define ADC_CHANNEL 0

// встроенный датчик температуры — канал 4
#define ADC_TEMP_CHANNEL 4

// опорное напряжение АЦП на плате Pico и число уровней 12-разрядного кода
#define ADC_VREF_V 3.3f
#define ADC_LEVELS 4096
#define CHARGE_PIN 22

int LED_PIN = 25;
uint8_t BUTTON_PIN = 15;

void platform_init(void) {
  gpio_init(LED_PIN);
  gpio_set_dir(LED_PIN, GPIO_OUT);

  gpio_init(BUTTON_PIN);
  gpio_set_dir(BUTTON_PIN, GPIO_IN);
  gpio_pull_up(BUTTON_PIN);

  gpio_init(CHARGE_PIN);
  gpio_set_dir(CHARGE_PIN, GPIO_OUT);
  platform_charge_set(false);

  adc_init();
  adc_gpio_init(ADC_PIN);
  adc_set_temp_sensor_enabled(true);
}

void platform_led_set(bool on){
  gpio_put(LED_PIN, on);
}

// нажата ли кнопка сейчас, без подавления дребезга
bool platform_button_read(void){
  return !gpio_get(BUTTON_PIN);
}

float platform_voltage_read(void)
{
    adc_select_input(ADC_CHANNEL);
    return adc_read() * ADC_VREF_V / ADC_LEVELS;
}

// температура кристалла по встроенному датчику, градусы Цельсия
float platform_temp_read(void)
{
  adc_select_input(ADC_TEMP_CHANNEL);
  return 27 - (adc_read() * ADC_VREF_V / ADC_LEVELS - 0.706) / 0.001721;
}
// выбрать канал датчика
// снять отсчёт и перевести код в вольты, как в platform_voltage_read()
// перевести вольты в градусы по формуле шага 1

void platform_charge_set(bool on)
{
    gpio_put(CHARGE_PIN, on);
}