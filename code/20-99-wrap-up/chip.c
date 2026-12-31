#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "board.h"
#include "chip.h"
#include "i2c.h"
#include "post-rtos.h"

#define UART_DATA       (*(volatile uint32_t *)0x40004000)
#define UART_STATE      (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL    (*(volatile uint32_t *)0x40004008)
#define UART_INTERRUPT  (*(volatile uint32_t *)0x4000400C)
#define UART_DIVIDER    (*(volatile uint32_t *)0x40004010)
#define LEDS            (*(volatile uint32_t *)0x40028000)
#define BUTTONS         (*(volatile uint32_t *)0x40028008)
#define NVIC_ISER       (*(volatile uint32_t *)0xE000E100)
#define NVIC_PRIORITIES ((volatile uint8_t *)0xE000E400)
#define RESET_CONTROL   (*(volatile uint32_t *)0xE000ED0C)
#define WATCHDOG_LOAD   (*(volatile uint32_t *)0x40008000)
#define WATCHDOG_MODE   (*(volatile uint32_t *)0x40008008)
#define WATCHDOG_CLEAR  (*(volatile uint32_t *)0x4000800C)
#define WATCHDOG_LOCK   (*(volatile uint32_t *)0x40008C00)

enum { SENDER_FULL = 1u << 0 };                         /* state */
enum { RECEIVED = 1u << 1 };                            /* interrupt */
enum { BOTH_ON = 3, RECEIVE_INTERRUPT = 1u << 3 };      /* control */
enum { CLOCK = 25000000, BAUD = 115200, END = 4 };
enum { LED_VALVE = 1u << 0, LED_FAN = 1u << 1 };
enum { WATCHDOG_KEY = 0x1ACCE551, WATCHDOG_MS = 1000 };
enum { FLAME_MS = 5 };                                  /* see board_flame */
enum { THERMOMETER = 0x48, MEMORY = 0x50 };             /* I2C addresses */

/* Thermometer and memory are at the same two wires. Whoever has this may use
   them. The control may have to wait here for one transfer of the saver. */
static SemaphoreHandle_t bus;

/* Survives a restart, but not a power failure. */
static struct note {
    uint32_t valid;
    struct board_past past;
} note __attribute__((section(".noinit")));

enum { NOTE_VALID = 0x7E57ED13 };

void uart0_receive(void);
void uart0_receive(void)
{
    struct message m = {.kind = CHARACTER};
    BaseType_t change = pdFALSE;

    UART_INTERRUPT = RECEIVED;          /* first delete the flag */
    m.as.value = (char)UART_DATA;
    post_send_from_handler(BOX_TALK, &m, &change);
    portYIELD_FROM_ISR(change);
}

/* Writes down why, and starts anew. */
_Noreturn static void restart(enum board_cause cause, uint32_t pc)
{
    note.past.cause = cause;
    note.past.pc = pc;
    if (cause == CAUSE_COMMAND) {
        note.past.in_a_row = 0;
    } else {
        note.past.in_a_row++;
    }
    __asm__ volatile ("dsb");           /* finish all writing first */
    RESET_CONTROL = 0x05FA0004;         /* the key 05FA, and "reset, please" */
    for (;;) {
        /* it takes a few cycles */
    }
}

/* The warning of the watchdog. It cannot be locked. */
void nmi(void);
void nmi(void)
{
    restart(CAUSE_WATCHDOG, 0);
}

__attribute__((used)) static void crashed(const uint32_t *frame)
{
    restart(CAUSE_CRASH, frame[6]);
}

/* A task uses psp, a handler msp. Bit 2 of lr says which one it was. */
__attribute__((naked)) void fault(void);
__attribute__((naked)) void fault(void)
{
    __asm__ volatile ("tst lr, #4\n\t"
                      "ite eq\n\t"
                      "mrseq r0, msp\n\t"
                      "mrsne r0, psp\n\t"
                      "b crashed");
}

struct board_past board_start(void)
{
    if (note.valid != NOTE_VALID) {     /* the power was off */
        note = (struct note){.valid = NOTE_VALID, .past = {.cause = CAUSE_POWER}};
    }
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON | RECEIVE_INTERRUPT;
    NVIC_PRIORITIES[0] = 64;            /* may call FreeRTOS, but before the tick */
    NVIC_ISER = 1u << 0;                /* UART 0, receiving */
    bus = xSemaphoreCreateMutex();
    configASSERT(bus != NULL);
    i2c_recover();
    WATCHDOG_LOCK = WATCHDOG_KEY;
    WATCHDOG_LOAD = WATCHDOG_MS * (CLOCK / 1000);
    WATCHDOG_MODE = 3;                  /* warn first, then reset */
    WATCHDOG_LOCK = 0;
    return note.past;
}

void board_feed(void)
{
    WATCHDOG_LOCK = WATCHDOG_KEY;
    WATCHDOG_CLEAR = 1;
    WATCHDOG_LOCK = 0;
}

void board_running_well(void)
{
    note.past.in_a_row = 0;
}

uint32_t board_ms(void)
{
    return xTaskGetTickCount();         /* one tick is one millisecond */
}

/* A terminal does not show what is typed. The device has to send it back. */
void board_echo(char c)
{
    if (c == '\r' || c == '\n') {
        board_write('\n');
    } else if (c == 8 || c == 127) {    /* one back, overwrite, one back */
        board_write(8);
        board_write(' ');
        board_write(8);
    } else if (c >= ' ') {
        board_write(c);
    }
}

void board_write(char c)
{
    if (c == '\n') {
        board_write('\r');
    }
    while (UART_STATE & SENDER_FULL) {
        /* wait until there is room */
    }
    UART_DATA = (unsigned char)c;
}

/* Our board has no burner. Two lamps stand for the valve and the fan. */
static uint32_t gas_since;

void board_burner(bool fan, bool valve, bool spark)
{
    uint32_t before = LEDS;

    (void)spark;
    if (valve && !(before & LED_VALVE)) {
        gas_since = board_ms();
    }
    LEDS = (valve ? LED_VALVE : 0u) | (fan ? LED_FAN : 0u);
}

/* Played: it burns a moment after the valve was opened. */
bool board_flame(void)
{
    return (LEDS & LED_VALVE) && board_ms() - gas_since >= FLAME_MS;
}

bool board_button(enum board_button which)
{
    return (BUTTONS >> which & 1u) != 0;
}

bool board_temperature(int *tenths)
{
    const uint8_t number = 0;           /* the register for the temperature */
    uint8_t raw[2] = {0};
    int value = 0;
    bool ok = false;

    xSemaphoreTake(bus, portMAX_DELAY);
    ok = i2c_write_read(THERMOMETER, &number, 1, raw, sizeof raw);
    xSemaphoreGive(bus);
    if (!ok) {
        return false;
    }
    value = (int16_t)(raw[0] << 8 | raw[1]) / 16;
    *tenths = value * 10 / 16;
    return true;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    const uint8_t from = (uint8_t)place;
    bool ok = false;

    xSemaphoreTake(bus, portMAX_DELAY);
    ok = i2c_write_read(MEMORY, &from, 1, data, size);
    xSemaphoreGive(bus);
    return ok;
}

static bool write_memory(const uint8_t *message, size_t size)
{
    bool ok = false;

    xSemaphoreTake(bus, portMAX_DELAY);
    ok = i2c_write(MEMORY, message, size);
    xSemaphoreGive(bus);
    return ok;
}

/* Up to 5 ms after a write, the EEPROM is busy, and does not answer. We sleep
   in between, and the others can use the bus. */
bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    const uint8_t *bytes = data;
    uint8_t message[1 + MEMORY_PAGE] = {(uint8_t)place};

    if (size > MEMORY_PAGE) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        message[1 + i] = bytes[i];
    }
    if (!write_memory(message, 1 + size)) {
        return false;
    }
    for (int i = 0; i < 10; i++) {
        if (write_memory(0, 0)) {
            return true;
        }
        vTaskDelay(1);
    }
    return false;
}

void board_restart(void)
{
    restart(CAUSE_COMMAND, 0);
}

/* FreeRTOS has found a mistake of ours. Without a note, nobody would know. */
void rtos_failed(const char *file, int line)
{
    (void)file;
    restart(CAUSE_CRASH, (uint32_t)line);
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name);
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    restart(CAUSE_CRASH, (uint32_t)name);
}
