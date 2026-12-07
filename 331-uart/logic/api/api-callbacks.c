#include "api/api.h"
#include "device/device.h"
#include "systime/systime.h"
#include "led-task/led-task.h"
#include "button-task/button-task.h"
#include "pi-task/pi-task.h"
#include "profiling/profiling.h"
#include "edge-task/edge-task.h"
#include "uart-task/uart-task.h"
#include "block-task/block-task.h"

#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>

// осциллограмма команды scope: блок АЦП на 8,2 мс и текст, который
// помещается в него на самой медленной скорости
#define SCOPE_SAMPLES PLATFORM_BLOCK_MAX
#define SCOPE_BAUD_MIN 9600
#define SCOPE_TEXT_MAX 4

#define ECHO_MAX_LENGTH 32

// строка команды text: ровно 32 символа, столько же мест в очереди приёма
static const char text_line[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV";

// блок команды block — 64 байта, вдвое длиннее очереди приёма
#define BLOCK_SIZE 64

static void cmd_help(const command_t *command);
static void cmd_info(const command_t *command);
static void cmd_uptime(const command_t *command);
static void cmd_pi_start(const command_t *command);
static void cmd_pi(const command_t *command);
static void cmd_led_enable(const command_t *command);
static void cmd_led_disable(const command_t *command);
static void cmd_led_blink(const command_t *command);
static void cmd_led_period(const command_t *command);
static void cmd_button(const command_t *command);
static void cmd_profiling(const command_t *command);
static void cmd_profiling_reset(const command_t *command);
static void cmd_edge(const command_t *command);
static void cmd_loop(const command_t *command);
static void cmd_echo(const command_t *command);
static void cmd_link(const command_t *command);
static void cmd_baud_shift(const command_t *command);
static void cmd_text(const command_t *command);
static void cmd_parity(const command_t *command);
static void cmd_block(const command_t *command);
static void cmd_scope(const command_t *command);

const api_command_t api_commands[] = {
    {"help", "list of commands", cmd_help},
    {"info", "device passport", cmd_info},
    {"uptime", "time since reset", cmd_uptime},
    {"led_enable", "led on", cmd_led_enable},
    {"led_disable", "led off", cmd_led_disable},
    {"led_blink", "led blink", cmd_led_blink},
    {"led_period", "led period ms: led_period [period]", cmd_led_period},
    {"button", "button status", cmd_button},
    {"pi_start", "start calculate pi: pi_start [terms]", cmd_pi_start},
    {"pi", "pi result", cmd_pi},
    {"profiling", "profiling", cmd_profiling},
    {"profiling_reset", "profiling reset", cmd_profiling_reset},
    {"edge", "rise and fall of the RC line: edge pp|od", cmd_edge},
    {"loop", "UART0 loopback: loop internal|pins", cmd_loop},
    {"echo", "text through UART0 and back: echo <text>", cmd_echo},
    {"link", "text from UART0 to UART1 and back: link <text>", cmd_link},
    {"baud_shift", "shift UART1 baud rate: baud_shift <percent>", cmd_baud_shift},
    {"text", "32 characters from UART1 to UART0", cmd_text},
    {"parity", "parity of UART0 and UART1: parity <rx> <tx>", cmd_parity},
    {"block", "64 bytes from UART1 to UART0: block irq|poll", cmd_block},
    {"scope", "UART0 line on ADC: scope <baud> <text>", cmd_scope},
};

const uint32_t api_commands_count = sizeof(api_commands) / sizeof(api_commands[0]);

// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в uint32_t.
static bool parse_u32(const char *text, uint32_t *value)
{
    // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
    if (!isdigit((unsigned char)text[0]))
    {
        return false;
    }

    char *end;
    errno = 0;
    unsigned long number = strtoul(text, &end, 10);

    // после числа остались символы или число не поместилось
    if (*end != '\0' || errno == ERANGE || number > UINT32_MAX)
    {
        return false;
    }

    *value = (uint32_t)number;
    return true;
}

static void cmd_info(const command_t *command)
{

    device_info_t info;
    device_get_info(&info);

    printf("name: %s\n", info.name);
    printf("version: %s\n", info.version);
    printf("project: %s\n", info.project);
    printf("repo: %s\n", info.repo);
    printf("board: %s\n", info.board);
    printf("serial: %s\n", info.serial);
    printf(
        "chip: manufacturer 0x%03x, part 0x%04x, revision %u\n",
        (unsigned int)info.chip_manufacturer,
        (unsigned int)info.chip_part,
        (unsigned int)info.chip_revision);
    printf("pico-sdk: %s\n", info.pico_sdk);
}

static void cmd_uptime(const command_t *command)
{
    printf("uptime: %llu ms\n", (long long unsigned int)systime_ms());
}

static void cmd_pi_start(const command_t *command)
{
    uint32_t terms = 1000000;
    if (command->argc > 1)
    {
        printf("error: usage pi_start [terms]\n");
        return;
    }

    if (command->argc != 0)
    {
        if (!parse_u32(command->argv[0], &terms))
        {
            printf("error: usage pi_start [terms]\n");
            return;
        }
    }

    if (terms == 0)
    {
        printf("error: terms must be greater than 0\n");
        return;
    }

    if (pi_task_start(terms))
    {
        printf("pi: started, %u terms\n", (unsigned int)terms);
    }
    else
    {
        printf("error: pi is busy\n");
    }
}

static void cmd_pi(const command_t *command)
{
    pi_task_result_t result = pi_task_get_result();
    switch (result.state)
    {
    case PI_STATE_NOT_STARTED:
        printf("pi: not started\n");
        break;

    case PI_STATE_PROCESS:
        printf("pi: running\n");
        break;

    case PI_STATE_FINISH:
        printf("pi: %.9f in %llu ms\n", result.pi, result.time / 1000);
        break;
    }
}

static void cmd_help(const command_t *command)
{
    for (uint32_t i = 0; i < api_commands_count; i++)
    {
        printf("%-16s %s\n", api_commands[i].name, api_commands[i].help);
    }
}

static char *led_state_string(void)
{
    switch (led_task_get_state())
    {
    case LED_STATE_ON:
        return "on";
    case LED_STATE_OFF:
        return "off";
    case LED_STATE_BLINK:
        return "blink";
    }
    return "";
}

static void print_led_info(void)
{
    printf("led: %s, period %u ms\n", led_state_string(), (unsigned int)led_task_get_period_ms());
}

static void cmd_led_enable(const command_t *command)
{
    led_task_set_state(LED_STATE_ON);
    print_led_info();
}

static void cmd_led_disable(const command_t *command)
{
    led_task_set_state(LED_STATE_OFF);
    print_led_info();
}

static void cmd_led_blink(const command_t *command)
{
    led_task_set_state(LED_STATE_BLINK);
    print_led_info();
}

static void cmd_led_period(const command_t *command)
{
    uint32_t period = 0;
    if (command->argc != 1 || !parse_u32(command->argv[0], &period))
    {
        printf("error: usage led_period <period_ms>\n");
        return;
    }
    if (!period)
    {
        printf("error: period_ms must be greater than 0\n");
    }
    led_task_set_period_ms(period);
    print_led_info();
}

static void cmd_button(const command_t *command)
{
    printf(
        "button: %s, presses %u\n",
        button_task_is_pressed() ? "pressed" : "released",
        (unsigned int)button_task_get_press_count());
}

static void cmd_profiling(const command_t *command)
{
#if PROFILING_ENABLED
    for (uint32_t id = 0; id < STOPWATCH_COUNT; ++id)
    {
        profiling_result_t result;
        profiling_get(id, &result);
        printf(
            "%-8s count %u mean %.2f us max %u us\n",
            result.name,
            (unsigned int)result.n,
            result.avg_us,
            (unsigned int)result.max_us);
    }
#else
    printf("profiling is disabled in this build\n");
#endif
}

static void cmd_profiling_reset(const command_t *command)
{
    profiling_reset();
    printf("profiling reset\n");
}

static void print_edge(platform_line_mode_t mode, bool ok,
                       uint32_t rise_us, uint32_t fall_us)
{
    const char *name = mode == PLATFORM_LINE_PUSH_PULL ? "pp" : "od";

    if (ok)
        printf("edge %s: rise %.1f ms, fall %.1f ms\n",
               name, rise_us / 1000.0, fall_us / 1000.0);
    else
        printf("edge %s: timeout\n", name);
}

static void cmd_edge(const command_t *command)
{
    platform_line_mode_t mode;

    if (command->argc == 1 && strcmp(command->argv[0], "pp") == 0)
        mode = PLATFORM_LINE_PUSH_PULL;
    else if (command->argc == 1 && strcmp(command->argv[0], "od") == 0)
        mode = PLATFORM_LINE_OPEN_DRAIN;
    else
    {
        puts("error: usage edge pp|od");
        return;
    }

    if (!edge_task_start(mode, print_edge))
        puts("error: edge is busy");
}

static void cmd_loop(const command_t *command)
{
    if (command->argc != 1)
    {
        puts("error: usage loop internal|pins");
        return;
    }

    const char *mode = command->argv[0];

    if (strcmp(mode, "internal") == 0)
    {
        platform_uart_loop_set(true);
    }
    else if (strcmp(mode, "pins") == 0)
    {
        platform_uart_loop_set(false);
    }
    else
    {
        puts("error: usage loop internal|pins");
        return;
    }

    printf("loop: %s\n", mode);
}

static void print_bytes(const uint8_t *data, size_t size)
{
    for (size_t i = 0; i < size; ++i)
    {
        putchar(isprint(data[i]) ? data[i] : '.');
    }
}

static void print_errors(uint32_t errors)
{
    printf("err:");

    if (errors == 0)
    {
        printf(" none");
        return;
    }

    if (errors & PLATFORM_UART_FE)
        printf(" FE");
    if (errors & PLATFORM_UART_PE)
        printf(" PE");
    if (errors & PLATFORM_UART_BE)
        printf(" BE");
    if (errors & PLATFORM_UART_OE)
        printf(" OE");
}

static void print_echo(const uint8_t *data, size_t size, uint32_t errors)
{
    printf("rx: ");
    print_bytes(data, size);
    putchar(' ');
    print_errors(errors);
    putchar('\n');
}

static void cmd_echo(const command_t *command)
{
    if (command->argc != 1)
    {
        puts("error: usage echo <text>");
        return;
    }

    const char *text = command->argv[0];
    size_t size = strlen(text);

    if (size > ECHO_MAX_LENGTH)
    {
        puts("error: text longer than 32");
        return;
    }

    if (!uart_task_start(PLATFORM_UART0, PLATFORM_UART0,
                         (const uint8_t *)text, size, print_echo))
    {
        puts("error: uart is busy");
    }
}

static void print_link_back(const uint8_t *data, size_t size, uint32_t errors)
{
    printf("1->0: ");
    print_bytes(data, size);
    putchar(' ');
    print_errors(errors);
    putchar('\n');
}

static void print_link_forth(const uint8_t *data, size_t size, uint32_t errors)
{
    printf("0->1: ");
    print_bytes(data, size);
    putchar(' ');
    print_errors(errors);
    putchar('\n');

    // Обратно отправляем именно те байты, которые принял UART1.
    if (!uart_task_start(PLATFORM_UART1, PLATFORM_UART0,
                         data, size, print_link_back))
    {
        puts("error: uart is busy");
    }
}

static void cmd_link(const command_t *command)
{
    if (command->argc != 1)
    {
        puts("error: usage link <text>");
        return;
    }

    const char *text = command->argv[0];
    size_t size = strlen(text);

    if (size > ECHO_MAX_LENGTH)
    {
        puts("error: text longer than 32");
        return;
    }

    if (!uart_task_start(PLATFORM_UART0, PLATFORM_UART1,
                         (const uint8_t *)text, size, print_link_forth))
    {
        puts("error: uart is busy");
    }
}

static void cmd_baud_shift(const command_t *command)
{
    if (command->argc != 1)
    {
        puts("error: usage baud_shift <percent>");
        return;
    }

    const char *arg = command->argv[0];
    char *end;
    errno = 0;
    long percent = strtol(arg, &end, 10);

    if (end == arg || *end != '\0')
    {
        puts("error: usage baud_shift <percent>");
        return;
    }

    if (errno == ERANGE || percent < -50 || percent > 50)
    {
        puts("error: percent must be -50..50");
        return;
    }

    // Каждый сдвиг считаем от исходной скорости, в том числе после других сдвигов.
    uint32_t baud = (uint32_t)(115200L * (100L + percent) / 100L);
    uint32_t actual = platform_uart_baud_set(PLATFORM_UART1, baud);
    printf("baud_shift: uart1 %lu baud\n", (unsigned long)actual);
}

static void print_text(const uint8_t *data, size_t size, uint32_t errors)
{
    printf("text: %u chars ", (unsigned int)size);
    print_bytes(data, size);
    putchar(' ');
    print_errors(errors);
    putchar('\n');
}

static void cmd_text(const command_t *command)
{
    if (command->argc != 0)
    {
        puts("error: usage text");
        return;
    }

    // В массиве 32 символа и завершающий ноль. Передаём 32 символа.
    if (!uart_task_start(PLATFORM_UART1, PLATFORM_UART0,
                         (const uint8_t *)text_line, sizeof(text_line) - 1,
                         print_text))
    {
        puts("error: uart is busy");
    }
}

static bool parse_parity(const char *word, platform_parity_t *parity)
{
    if (strcmp(word, "none") == 0)
        *parity = PLATFORM_PARITY_NONE;
    else if (strcmp(word, "even") == 0)
        *parity = PLATFORM_PARITY_EVEN;
    else if (strcmp(word, "odd") == 0)
        *parity = PLATFORM_PARITY_ODD;
    else
        return false;

    return true;
}

static void cmd_parity(const command_t *command)
{
    platform_parity_t rx_parity;
    platform_parity_t tx_parity;

    if (command->argc != 2 ||
        !parse_parity(command->argv[0], &rx_parity) ||
        !parse_parity(command->argv[1], &tx_parity))
    {
        puts("error: usage parity none|even|odd none|even|odd");
        return;
    }

    platform_uart_parity_set(PLATFORM_UART0, rx_parity);
    platform_uart_parity_set(PLATFORM_UART1, tx_parity);

    printf("parity: uart0 %s, uart1 %s\n",
           command->argv[0], command->argv[1]);
}

static uint8_t block_data[BLOCK_SIZE];
static bool block_uses_irq;

static void print_block(const uint8_t *data, size_t size, uint32_t errors)
{
    platform_uart_rx_irq_set(false);

    // В poll ожидаем первые 32 байта. Сравниваем ровно принятый префикс.
    bool match = size > 0 && size <= sizeof(block_data) &&
                 memcmp(data, block_data, size) == 0;

    printf("block %s: %u/%u %s, ",
           block_uses_irq ? "irq" : "poll",
           (unsigned int)size,
           (unsigned int)sizeof(block_data),
           match ? "match" : "mismatch");

    print_errors(errors);
    putchar('\n');
}

static void cmd_block(const command_t *command)
{
    if (command->argc != 1)
    {
        puts("error: usage block irq|poll");
        return;
    }

    bool use_irq;
    if (strcmp(command->argv[0], "irq") == 0)
    {
        use_irq = true;
    }
    else if (strcmp(command->argv[0], "poll") == 0)
    {
        use_irq = false;
    }
    else
    {
        puts("error: usage block irq|poll");
        return;
    }

    for (size_t i = 0; i < sizeof(block_data); ++i)
    {
        block_data[i] = (uint8_t)i;
    }

    if (!uart_task_start(PLATFORM_UART1, PLATFORM_UART0,
                         block_data, sizeof(block_data), print_block))
    {
        puts("error: uart is busy");
        return;
    }

    block_uses_irq = use_irq;
    platform_uart_rx_irq_set(use_irq);
}

static uint32_t scope_baud;
static uint8_t scope_rx[SCOPE_TEXT_MAX];
static size_t scope_rx_size;
static uint32_t scope_rx_errors;

static void scope_set_baud(uint32_t baud)
{
    platform_uart_baud_set(PLATFORM_UART0, baud);
    platform_uart_baud_set(PLATFORM_UART1, baud);
}

static void print_scope_rx(const uint8_t *data, size_t size, uint32_t errors)
{
    scope_rx_size = size < sizeof(scope_rx) ? size : sizeof(scope_rx);
    memcpy(scope_rx, data, scope_rx_size);
    scope_rx_errors = errors;
}

static void print_scope(const uint16_t *samples, uint32_t count,
                        uint32_t time_us)
{
    (void)time_us;
    scope_set_baud(115200);

    printf("scope: %lu samples, %lu Hz, %lu baud, uart1 ",
           (unsigned long)count,
           (unsigned long)PLATFORM_SAMPLE_RATE_HZ,
           (unsigned long)scope_baud);
    print_bytes(scope_rx, scope_rx_size);
    putchar(' ');
    print_errors(scope_rx_errors);
    putchar('\n');

    for (uint32_t i = 0; i < count; ++i)
    {
        printf("%u", (unsigned int)samples[i]);
        putchar((i % 16 == 15 || i + 1 == count) ? '\n' : ' ');
    }

    puts("scope: end");
}

static void cmd_scope(const command_t *command)
{
    uint32_t baud;

    if (command->argc != 2 ||
        !parse_u32(command->argv[0], &baud) ||
        baud < SCOPE_BAUD_MIN || baud > 115200)
    {
        puts("error: usage scope <baud> <text>");
        return;
    }

    const char *text = command->argv[1];
    size_t size = strlen(text);
    if (size == 0 || size > SCOPE_TEXT_MAX)
    {
        puts("error: usage scope <baud> <text>");
        return;
    }

    if (platform_adc_busy())
    {
        puts("error: adc busy");
        return;
    }

    if (uart_task_busy())
    {
        puts("error: uart is busy");
        return;
    }

    scope_baud = baud;
    scope_rx_size = 0;
    scope_rx_errors = 0;
    scope_set_baud(baud);

    if (!block_task_start(SCOPE_SAMPLES, print_scope))
    {
        scope_set_baud(115200);
        puts("error: adc busy");
        return;
    }

    // Захват уже идёт. Первые отсчёты покажут линию до старт-бита.
    // Занятость проверена выше, размер 1..4 укладывается в UART_TASK_MAX.
    uart_task_start(PLATFORM_UART0, PLATFORM_UART1,
                    (const uint8_t *)text, size, print_scope_rx);
}