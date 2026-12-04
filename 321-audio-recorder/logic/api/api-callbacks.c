#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "api-commands.h"
#include "api.h"
#include "button-task/button-task.h"
#include "device/device.h"
#include "errno.h"
#include "firmware.h"
#include "led-task/led-task.h"
#include "logging/log.h"
#include "pi-task/pi-task.h"
#include "profiling/profiling.h"
#include "stdio-text-protocol/stdio-text-protocol.h"
#include "systime/systime.h"
#include "platform/platform.h"
#include "telemetry-task/telemetry-task.h"

#define TELEMETRY_DEFAULT_PERIOD_MS 100

// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в uint32_t.
static bool parse_u32(const char* text, uint32_t* value) {
  // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
  if (!isdigit((unsigned char)text[0])) {
    return false;
  }

  char* end;
  errno = 0;
  unsigned long number = strtoul(text, &end, 10);

  // после числа остались символы или число не поместилось
  if (*end != '\0' || errno == ERANGE || number > UINT32_MAX) {
    return false;
  }

  *value = (uint32_t)number;
  return true;
}

static void print_led_state(void) {
  led_state_t state = led_task_get_state();
  printf("led: %s, period %u ms\n",
         state == LED_STATE_OFF  ? "off"
         : state == LED_STATE_ON ? "on"
                                 : "blink",
         (unsigned)led_task_get_period_ms());
}

static void cmd_pi_start(const command_t* command) {
  uint32_t terms = PI_TERMS_DEFAULT;

  if (command->argc > 1) {
    printf("error: usage pi_start [<terms>]\n");
    return;
  }
  if (command->argc == 1 && !parse_u32(command->argv[0], &terms)) {
    printf("error: usage pi_start [<terms>]\n");
    return;
  }
  if (terms == 0) {
    printf("error: terms must be greater than 0\n");
    return;
  }
  if (!pi_task_start(terms)) {
    printf("error: pi is busy\n");
    return;
  }
  printf("pi: started, %u terms\n", (unsigned)terms);
}

static void cmd_pi(const command_t* command) {
  pi_state_t state = pi_task_get_state();
  switch (state) {
    case PI_STATE_INIT:
      printf("pi: not started\n");
      break;
    case PI_STATE_CALC:
      printf("pi: running\n");
      break;
    case PI_STATE_DONE: {
      double result;
      uint64_t time_ms;
      pi_task_get_result(&result, &time_ms);
      printf("pi: %f in %llu ms\n", result, (unsigned long long)time_ms);
      break;
    }
    default:
      break;
  }
}
static void cmd_info(const command_t* command) {
  device_info_t info;
  device_get_info(&info);
  printf("name: %s\n", FIRMWARE_NAME);
  printf("version: %s\n", FIRMWARE_VERSION);
  printf("project: %s\n", FIRMWARE_PROJECT);
  printf("repo: %s\n", FIRMWARE_REPO);
  printf("board: %s\n", info.device_board);
  printf("serial: %s\n", info.board_id);
  printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n",
         (unsigned)info.manufacturer, (unsigned)info.part,
         (unsigned)info.chip_revision);
  printf("pico-sdk: %s\n", info.sdk_version);
}

static void cmd_uptime(const command_t* command) {
  printf("uptime: %llu ms\n", systime_ms());
}

static void cmd_help(const command_t* command);

static void cmd_led_period(const command_t* command) {
  uint32_t period_ms;

  if (command->argc != 1 || !parse_u32(command->argv[0], &period_ms)) {
    printf("error: usage led_period <period_ms>\n");
    return;
  }

  // годится ли такой период, решает задача светодиода
  if (!led_task_set_period_ms(period_ms)) {
    printf("error: period_ms must be greater than 0\n");
    return;
  }

  // ответ: состояние и период светодиода
  print_led_state();
}

static void cmd_led_enable(const command_t* command) {
  led_task_set_state(LED_STATE_ON);
  print_led_state();
}
static void cmd_led_disable(const command_t* command) {
  led_task_set_state(LED_STATE_OFF);
  print_led_state();
}
static void cmd_led_blink(const command_t* command) {
  led_task_set_state(LED_STATE_BLINK);
  print_led_state();
}

static void cmd_button(const command_t* command) {
  printf("button: %s, presses %u\n",
         button_task_is_pressed() ? "pressed" : "released",
         (unsigned)button_task_get_press_count());
}

static void cmd_profiling(const command_t* command) {
  if (PROFILING_STOPWATCHES_COUNT == 0) {
    printf("profiling is disabled in this build\n");
    return;
  }

  profiling_result_t r;

  for (uint32_t id = 0; id < PROFILING_STOPWATCHES_COUNT; id++) {
    if (profiling_get(id, &r)) {
      //      loop       count 812345     mean 5.12 us  max 498 us
      printf("%-10s count %-8u mean %.2f us  max %u us\n", r.name,
             (unsigned)r.count, r.mean_us, (unsigned)r.max_us);
    }
  }
}

static void cmd_profiling_reset(const command_t* command) {
  profiling_reset();
  printf("profiling reset\n");
}

static void cmd_get_voltage(const command_t *command)
{
  printf("voltage: %.3f V\n", platform_voltage_read());
}

static void cmd_get_temp(const command_t *command)
{
  printf("temp: %.1f C\n", platform_temp_read());
}

static void cmd_telemetry_start(const command_t *command)
{
    uint32_t period = 0;
    if (command->argc == 0)
    {
        period = TELEMETRY_DEFAULT_PERIOD_MS;
    }
    else if (command->argc > 1 || !parse_u32(command->argv[0], &period))
    {
        printf("error: usage tm_start [<period_ms>]\n");
        return;
    }
    if (period < 10)
    {
        printf("error: period_ms must be at least 10\n");
        return;
    }
    if (telemetry_task_start(period))
    {
        printf("telemetry: started, period %u ms\n",
               (unsigned)telemetry_task_get_period_ms());
    }
    else
    {
        printf("error: period_ms must be at least 10\n");
    }
}
static void cmd_telemetry_stop(const command_t *command)
{
  telemetry_task_stop();
  printf("telemetry: stopped\n");
}

// одна строка потока телеметрии: время отсчёта, напряжение и температура
void api_print_telemetry(const telemetry_record_t *record)
{
  printf("tm: %llu %.3f %.1f\n", (unsigned long long)record->time_us,
         record->voltage_v, record->temp_c);
}

static void cmd_charge_on(const command_t *command)
{
    platform_charge_set(true);
    printf("charge: on\n");
}

static void cmd_charge_off(const command_t *command)
{
    platform_charge_set(false);
    printf("charge: off\n");
}

static void cmd_timer_blink_start(const command_t *command)
{
    uint32_t period = 0;
    const char *error1 = "error: period_ms must be 10..60000\n";
    const char *error2 = "error: usage timer_blink_start <period_ms>\n";

    if (command->argc == 0 || command->argc > 1 || !parse_u32(command->argv[0], &period))
    {
        (void)platform_blink_stop();
        printf(error2);
        return;
    }
    if (period < 10 || period > 60000)
    {
        (void)platform_blink_stop();
        printf(error1);
        return;
    }
    if (platform_blink_start(period))
    {
        printf("timer_blink: started, period %d ms\n", (int)platform_blink_period_ms());
    }
    else
    {
        (void)platform_blink_stop();
        printf(error2);
    }
}

static void cmd_timer_blink_stop(const command_t *command)
{
    printf("timer_blink: stopped, %d toggles\n", (int)platform_blink_stop());
}

const api_command_t api_commands[] = {
    {"help", "list of commands", cmd_help},
    {"info", "device passport", cmd_info},
    {"uptime", "time since reset", cmd_uptime},
    {"pi_start", "start pi calculation: pi_start [terms]", cmd_pi_start},
    {"pi", "pi calculation result or state", cmd_pi},
    {"led_enable", "enable led", cmd_led_enable},
    {"led_disable", "disable led", cmd_led_disable},
    {"led_blink", "toggle led blinking", cmd_led_blink},
    {"led_period", "set led period in ms: led_period <period_ms>", cmd_led_period},
    {"button", "show button state and press count", cmd_button},
    {"profiling", "stopwatch results", cmd_profiling},
    {"profiling_reset", "reset stopwatch results", cmd_profiling_reset},
    {"get_voltage", "voltage on GP26, ADC input 0", cmd_get_voltage },
    {"get_temp", "chip temperature, degrees Celsius", cmd_get_temp },
    {"tm_start", "telemetry start [period]", cmd_telemetry_start},
    {"tm_stop", "telemetry stop [period]", cmd_telemetry_stop},
    {"charge_on", "charge on", cmd_charge_on},
    {"charge_off", "charge off", cmd_charge_off},
    {"timer_blink_start", "blink led by timer: timer_blink_start <period_ms>", cmd_timer_blink_start},
    {"timer_blink_stop", "stop timer blink, number of toggles", cmd_timer_blink_stop},

};

const uint32_t api_command_count =
    sizeof(api_commands) / sizeof(api_commands[0]);

static void cmd_help(const command_t* command) {
  for (uint32_t i = 0; i < api_command_count; i++) {
    printf("%-16s %s\n", api_commands[i].name, api_commands[i].help);
  }
}