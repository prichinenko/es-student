#include "edge-task.h"
#include "systime/systime.h"

typedef enum
{
    IDLE,
    DISCHARGE,
    RISE,
    CHARGE,
    FALL
} phase_t;

static phase_t phase;
static platform_line_mode_t mode;
static edge_task_callback_t report;
static uint64_t started_us;
static uint32_t rise_us;

static void enter(phase_t next)
{
    phase = next;
    started_us = systime_us();
}

static void finish(bool ok, uint32_t fall_us)
{
    phase = IDLE;
    report(mode, ok, ok ? rise_us : 0, fall_us);
}

bool edge_task_start(platform_line_mode_t requested, edge_task_callback_t on_done)
{
    if (phase != IDLE || !on_done)
        return false;

    mode = requested;
    report = on_done;
    platform_line_set(mode, false);
    enter(DISCHARGE);
    return true;
}

void edge_task_handle(void)
{
    if (phase == IDLE)
        return;

    float volts = platform_voltage_read();
    uint64_t elapsed = systime_us() - started_us;

    if (elapsed >= 2000000)
    {
        platform_line_set(mode, false);
        finish(false, 0);
        return;
    }

    switch (phase)
    {
    case DISCHARGE:
        if (volts < 0.05f)
        {
            platform_line_set(mode, true);
            enter(RISE);
        }
        break;

    case RISE:
        if (volts > 2.0f)
        {
            rise_us = (uint32_t)elapsed;
            enter(CHARGE);
        }
        break;

    case CHARGE:
        if (volts > 3.2f)
        {
            platform_line_set(mode, false);
            enter(FALL);
        }
        break;

    case FALL:
        if (volts < 1.3f)
            finish(true, (uint32_t)elapsed);
        break;

    case IDLE:
        break;
    }
}