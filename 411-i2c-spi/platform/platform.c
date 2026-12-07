#include "platform/platform.h"
#include "hardware/i2c.h"
#include "pico/stdlib.h"

enum
{
    SDA_PIN = 8,
    SCL_PIN = 9,
    BUS_BAUD = 100000,
    I2C_TIMEOUT_US = 10000
};

void platform_master_init(void)
{
    stdio_init_all();

    i2c_init(i2c0, BUS_BAUD);
    gpio_disable_pulls(SDA_PIN);
    gpio_disable_pulls(SCL_PIN);
    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
}

bool platform_i2c_write(uint8_t address, uint8_t reg, uint8_t value)
{
    const uint8_t bytes[] = {reg, value};

    return i2c_write_timeout_us(i2c0, address, bytes, sizeof(bytes),
                                false, I2C_TIMEOUT_US) == sizeof(bytes);
}

bool platform_i2c_read(uint8_t address, uint8_t reg, uint8_t *value)
{
    // Оставляем шину занятой для повторного START перед чтением.
    if (i2c_write_timeout_us(i2c0, address, &reg, 1,
                             true, I2C_TIMEOUT_US) != 1)
    {
        return false;
    }

    // Читаем один байт и завершаем транзакцию сигналом STOP.
    return i2c_read_timeout_us(i2c0, address, value, 1,
                               false, I2C_TIMEOUT_US) == 1;
}