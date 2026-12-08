#pragma once

void logic_handle(void)
{
    // при нулевом периоде вернуться

    uint64_t now = platform_time_us(NULL);
    // если срок next_poll_us не наступил, вернуться

    next_poll_us = now + (uint64_t)period_ms * 1000;
    // опросить датчик, как в шаге 3
}