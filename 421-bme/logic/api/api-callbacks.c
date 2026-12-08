static platform_bme_bus_t bus = {.address = 0x76};
static bme280_t sensor = {
    .interface = &bus,
    .read = platform_bme_read,
    .log = platform_bme_log,
};

static bool read_decimal(const char *text, uint32_t max, uint32_t *value)
{
    if (*text == '+' || *text == '-')
        return false;

    char *end;
    errno = 0;
    unsigned long result = strtoul(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE || result > max)
        return false;

    *value = (uint32_t)result;
    return true;
}

static const char *status_name(bme280_status_t status)
{
    static const char *const names[] = {
        [BME280_OK] = "BME280_OK",
        [BME280_BAD_ARGUMENT] = "BME280_BAD_ARGUMENT",
        [BME280_IO_ERROR] = "BME280_IO_ERROR",
        [BME280_WRONG_DEVICE] = "BME280_WRONG_DEVICE",
        [BME280_TIMEOUT] = "BME280_TIMEOUT",
        [BME280_UNIMPLEMENTED] = "BME280_UNIMPLEMENTED",
        [BME280_NOT_INITIALIZED] = "BME280_NOT_INITIALIZED",
    };
    return names[status];
}

static void bme_init(const command_t *command)
{
    // без аргументов взять адрес из bus.address: после запуска там 0x76,
    // а после команды с явным адресом — последний сохранённый адрес
    // при одном аргументе разобрать его через read_byte() и проверить, что это 0x76 или 0x77
    // если аргументов больше одного, разбор не удался или указан другой адрес,
    // напечатать BME280_BAD_ARGUMENT и выйти
    // сохранить адрес в bus.address
    // вызвать bme280_init() и напечатать имя статуса
}

static void bme_id(const command_t *command)
{
    // без аргументов напечатать статус bme280_check_id(), иначе BME280_BAD_ARGUMENT
}

static void read_regs(const command_t *command)
{
    // разобрать номер регистра через read_byte(), число байтов length через read_decimal()
    // с пределом 256 - reg, нулевое число байтов не принимать
    uint8_t buffer[256];
    // вызвать bme280_read_reg(&sensor, reg, buffer, length) и напечатать имя статуса без перевода строки
    // при BME280_OK напечатать каждый байт через " 0x%02X"
    puts("");
}

const api_command_t api_commands[] = {
    {"bme_init", "[address]", bme_init},
    {"bme_id", "check chip ID", bme_id},
    {"read_regs", "<register> <count>", read_regs},
};