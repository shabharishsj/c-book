/* The board mps2-an385: Cortex-M3 with 25 MHz. The addresses are from its manual. */
#include "board.h"
#include "i2c.h"
#include "ring.h"

#define UART_DATA       (*(volatile uint32_t *)0x40004000)
#define UART_STATE      (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL    (*(volatile uint32_t *)0x40004008)
#define UART_INTERRUPT  (*(volatile uint32_t *)0x4000400C)
#define UART_DIVIDER    (*(volatile uint32_t *)0x40004010)
#define LEDS            (*(volatile uint32_t *)0x40028000)
#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD    (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VALUE   (*(volatile uint32_t *)0xE000E018)
#define NVIC_ISER       (*(volatile uint32_t *)0xE000E100)
#define RESET_CONTROL   (*(volatile uint32_t *)0xE000ED0C)
#define WATCHDOG_LOAD   (*(volatile uint32_t *)0x40008000)
#define WATCHDOG_MODE   (*(volatile uint32_t *)0x40008008)
#define WATCHDOG_CLEAR  (*(volatile uint32_t *)0x4000800C)
#define WATCHDOG_LOCK   (*(volatile uint32_t *)0x40008C00)

enum { CLOCK = 25000000, BAUD = 115200 };
enum { SENDER_FULL = 1u << 0, RECEIVED = 1u << 1 };
enum { BOTH_ON = 3, RECEIVE_INTERRUPT = 1u << 3 };
enum { LED_SIREN = 1u << 0, LED_LAMP = 1u << 1 };
enum { WATCHDOG_KEY = 0x1ACCE551, WATCHDOG_MS = 1000 };
enum { THERMOMETER = 0x48, MEMORY = 0x50, MEMORY_BUSY_MS = 10 };

static volatile uint32_t ms;
static struct ring typed;               /* uart0_receive puts in, board_read takes out */

/* Survives a restart, but not a power failure. */
enum { BITTEN = 0x7E57ED13 };
static uint32_t note __attribute__((section(".noinit")));

void systick(void);
void systick(void)
{
    ms++;
}

void uart0_receive(void);
void uart0_receive(void)
{
    UART_INTERRUPT = RECEIVED;          /* first delete the flag, then read */
    ring_put(&typed, (char)UART_DATA);  /* if it is full, the ring counts it */
}

/* The warning of the watchdog: the program hangs. */
void nmi(void);
void nmi(void)
{
    note = BITTEN;
    __asm__ volatile ("dsb");
    RESET_CONTROL = 0x05FA0004;
    for (;;) {
        /* it takes a few cycles */
    }
}

/* A crash is treated in the same way. */
void fault(void);
void fault(void)
{
    nmi();
}

bool board_start(void)
{
    bool by_watchdog = note == BITTEN;

    note = 0;
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON | RECEIVE_INTERRUPT;
    NVIC_ISER = 1u << 0;                /* UART 0, receiving */
    SYSTICK_LOAD = CLOCK / 1000 - 1;
    SYSTICK_VALUE = 0;
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
    i2c_recover();
    WATCHDOG_LOCK = WATCHDOG_KEY;
    WATCHDOG_LOAD = WATCHDOG_MS * (CLOCK / 1000);
    WATCHDOG_MODE = 3;                  /* warn first, then reset */
    WATCHDOG_LOCK = 0;
    return by_watchdog;
}

uint32_t board_ms(void)
{
    return ms;
}

void board_sleep(void)
{
    __asm__ volatile ("wfi");           /* at the latest, the next tick wakes us */
}

void board_feed(void)
{
    WATCHDOG_LOCK = WATCHDOG_KEY;
    WATCHDOG_CLEAR = 1;
    WATCHDOG_LOCK = 0;
}

/* TMP105: register 0, two bytes, in sixteenths of a degree, shifted by 4. */
bool board_temperature(int *tenths)
{
    const uint8_t number = 0;
    uint8_t raw[2] = {0};

    if (!i2c_write_read(THERMOMETER, &number, 1, raw, sizeof raw)) {
        return false;
    }
    *tenths = (int16_t)(raw[0] << 8 | raw[1]) / 16 * 10 / 16;
    return true;
}

/* Our board has no siren. Two of its LEDs play siren and lamp. */
void board_outputs(bool siren, bool lamp)
{
    LEDS = (siren ? LED_SIREN : 0u) | (lamp ? LED_LAMP : 0u);
}

void board_write(char c)
{
    if (c == '\n') {
        board_write('\r');
    }
    while (UART_STATE & SENDER_FULL) {
        /* wait until there is room: at most 87 microseconds */
    }
    UART_DATA = (unsigned char)c;
}

/* A terminal does not show what is typed. The device sends it back. */
static void echo(char c)
{
    if (c == '\r') {
        board_write('\n');
    } else if (c == 8 || c == 127) {    /* one back, a space over it, one back */
        board_write(8);
        board_write(' ');
        board_write(8);
    } else if (c >= ' ') {
        board_write(c);
    }
}

bool board_read(char *c)
{
    if (!ring_take(&typed, c)) {
        return false;
    }
    echo(*c);
    return true;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    const uint8_t from = (uint8_t)place;

    return i2c_write_read(MEMORY, &from, 1, data, size);
}

/* After a write, the EEPROM is busy for up to 5 ms, and does not answer. */
bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    const uint8_t *bytes = data;
    uint8_t message[1 + MEMORY_PAGE] = {(uint8_t)place};
    uint32_t start = 0;

    if (size > MEMORY_PAGE) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        message[1 + i] = bytes[i];
    }
    if (!i2c_write(MEMORY, message, 1 + size)) {
        return false;
    }
    start = ms;
    while (!i2c_write(MEMORY, NULL, 0)) {
        if (ms - start > MEMORY_BUSY_MS) {
            return false;
        }
    }
    return true;
}
