#include "telemetry-task/telemetry-task.h"
#include "platform/platform.h"
#include "systime/systime.h"

static uint32_t telemetry_period_ms;
static telemetry_state_t telemetry_state;
static uint64_t telemetry_last_us;
static telemetry_task_callback_t telemetry_callback;

// telemetry_task_init(): запомнить функцию для записей, состояние IDLE
void telemetry_task_init(telemetry_task_callback_t on_record)
{
    telemetry_period_ms = 10;
    telemetry_state = TELEMETRY_STATE_IDLE;
    telemetry_callback = on_record;
}
// telemetry_task_start(): период меньше 10 мс не принять,
// запомнить период, первую запись — на ближайшей итерации, состояние RUN
bool telemetry_task_start(uint32_t period_ms)
{
    if (period_ms >= 10)
    {
        telemetry_period_ms = period_ms;
        // первая запись — на ближайшей итерации
        telemetry_last_us = systime_us() - (uint64_t)period_ms * 1000;
        telemetry_state = TELEMETRY_STATE_RUN;
        return true;
    }
    return false;
}
// telemetry_task_stop(): состояние IDLE
void telemetry_task_stop(void)
{
    telemetry_state = TELEMETRY_STATE_IDLE;
}
// telemetry_task_handle():
void telemetry_task_handle(void)
{
    if (telemetry_state == TELEMETRY_STATE_RUN &&
        systime_period_elapsed(&telemetry_last_us,
                                (uint64_t)telemetry_period_ms * 1000))
    {
        if (telemetry_callback)
        {
            telemetry_record_t record = {
                .time_us = systime_us(),
                .voltage_v = platform_voltage_read(),
                .temp_c = platform_temp_read()};
            telemetry_callback(&record);
        }
    }
}
// в состоянии RUN, если прошёл период:
//     записать время systime_us(), напряжение и температуру у platform
//     отдать запись функции, полученной при запуске

telemetry_state_t telemetry_task_get_state(void)
{
    return telemetry_state;
}

uint32_t telemetry_task_get_period_ms(void)
{
    return telemetry_period_ms;
}