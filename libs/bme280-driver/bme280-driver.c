#include "bme280-driver.h"

static bme280_status_t check_id(bme280_t *sensor)
{
    uint8_t id;
    if (!sensor->read(sensor->interface, 0xD0, &id, 1))
        return BME280_IO_ERROR;

    return id == 0x60 ? BME280_OK : BME280_WRONG_DEVICE;
}

bme280_status_t bme280_check_id(bme280_t *sensor)
{
    if (sensor == NULL)
        return BME280_BAD_ARGUMENT;
    if (!sensor->_init)
        return BME280_NOT_INITIALIZED;

    if (sensor->read == NULL)
        return BME280_BAD_ARGUMENT;

    return check_id(sensor);
}

bme280_status_t bme280_init(bme280_t *sensor)
{
    // если sensor равен NULL, вернуть BME280_BAD_ARGUMENT
    // сбросить _init и ready
    // если read не задана, вернуть BME280_BAD_ARGUMENT

    bme280_status_t status = check_id(sensor);
    // при BME280_IO_ERROR и заданной log вывести «Не удалось прочитать регистр ID»
    // установить _init только при BME280_OK
    return status;
}

bme280_status_t bme280_read_reg(bme280_t *sensor, uint8_t reg,
                                uint8_t *buffer, size_t length)
{
    // проверить sensor и _init, как в bme280_check_id()
    // проверить read, buffer и условие 1 <= length <= 0x100 - reg
    // вернуть BME280_OK после полного чтения, иначе BME280_IO_ERROR
}

bme280_status_t bme280_write_reg(bme280_t *sensor, uint8_t reg, uint8_t value)
{
    // проверить sensor и _init
    return BME280_UNIMPLEMENTED;
}

// bme280_measure_raw() и bme280_measure() устроены так же, как bme280_write_reg()
