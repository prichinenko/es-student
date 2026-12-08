#include "platform.h"

bool platform_bme_read(void *interface, uint8_t reg, uint8_t *buffer, size_t length)
{
    const platform_bme_bus_t *bus = interface;
    absolute_time_t deadline = make_timeout_time_us(I2C_TIMEOUT_US);
    if (i2c_write_blocking_until(i2c0, bus->address, &reg, 1, true, deadline) != 1)
        return false;

    return i2c_read_blocking_until(i2c0, bus->address, buffer, length, false, deadline) == (int)length;
}

void platform_bme_log(void *interface, const char *message)
{
    (void)interface;
    puts(message);
}