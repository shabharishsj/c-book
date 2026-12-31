#include "board.h"
#include "i2c.h"
#include "ring.h"

#define UART_DATA       (*(volatile uint32_t *)0x40004000)
#define UART_STATE      (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL    (*(volatile uint32_t *)0x40004008)
#define UART_INTERRUPT  (*(volatile uint32_t *)0x4000400C)
#define UART_DIVIDER    (*(volatile uint32_t *)0x40004010)
#define LEDS            (*(volatile uint32_t *)0x40028000)
#define BUTTONS         (*(volatile uint32_t *)0x40028008)
#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD    (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VALUE   (*(volatile uint32_t *)0xE000E018)
#define NVIC_ISER       (*(volatile uint32_t *)0xE000E100)
#define RESET_CONTROL   (*(volatile uint32_t *)0xE000ED0C)

enum { SENDER_FULL = 1u << 0 };                         /* state */
enum { RECEIVED = 1u << 1 };                            /* interrupt */
enum { BOTH_ON = 3, RECEIVE_INTERRUPT = 1u << 3 };      /* control */
enum { CLOCK = 25000000, BAUD = 115200, LED0 = 1u << 0, END = 4 };
enum { INPUT = 64 };
enum { THERMOMETER = 0x48, MEMORY = 0x50 };             /* I2C addresses */

_Static_assert(RING_SIZE_OK(INPUT), "INPUT must be a power of two");

/* Shared with the interrupt. */
static volatile uint32_t ms;
static volatile char input[INPUT];
static struct ring input_ring;          /* only with interrupts locked */

static bool on = true;

static uint32_t lock(void)
{
    uint32_t before = 0;

    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (before) : : "memory");
    return before;
}

static void unlock(uint32_t before)
{
    __asm__ volatile ("msr primask, %0" : : "r" (before) : "memory");
}

/* 1000 times per second. */
void systick(void);
void systick(void)
{
    ms++;
}

void uart0_receive(void);
void uart0_receive(void)
{
    unsigned int place = 0;
    char c = 0;

    UART_INTERRUPT = RECEIVED;          /* first delete the flag */
    c = (char)UART_DATA;
    if (ring_put(&input_ring, INPUT, &place)) {
        input[place] = c;
    }
}

void board_start(void)
{
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON | RECEIVE_INTERRUPT;
    NVIC_ISER = 1u << 0;                /* UART 0, receiving */
    SYSTICK_LOAD = CLOCK / 1000 - 1;
    SYSTICK_VALUE = 0;
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
    i2c_recover();
}

bool board_is_on(void)
{
    return on;
}

uint32_t board_ms(void)
{
    return ms;
}

void board_sleep(void)
{
    __asm__ volatile ("wfi");           /* at the latest, the next tick wakes us */
}

/* A terminal does not show what is typed. The device has to send it back. */
static void echo(char c)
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

bool board_read(char *c)
{
    unsigned int place = 0;
    uint32_t before = lock();
    bool any = ring_take(&input_ring, INPUT, &place);

    if (any) {
        *c = input[place];
    }
    unlock(before);
    if (any && *c == END) {             /* Ctrl+D: only for our experiments */
        on = false;
        return false;
    }
    if (any) {
        echo(*c);
    }
    return any;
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

void board_heating(bool heating)
{
    if (heating) {
        LEDS |= LED0;
    } else {
        LEDS &= ~(uint32_t)LED0;
    }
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

    if (!i2c_write_read(THERMOMETER, &number, 1, raw, sizeof raw)) {
        return false;
    }
    value = (int16_t)(raw[0] << 8 | raw[1]) / 16;
    *tenths = value * 10 / 16;
    return true;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    const uint8_t from = (uint8_t)place;

    return i2c_write_read(MEMORY, &from, 1, data, size);
}

/* Up to 5 ms after a write, the EEPROM is busy, and does not answer. */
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
    while (!i2c_write(MEMORY, 0, 0)) {
        if (ms - start > 10) {
            return false;
        }
    }
    return true;
}

void board_restart(void)
{
    __asm__ volatile ("dsb");           /* finish all writing first */
    RESET_CONTROL = 0x05FA0004;         /* the key 05FA, and "reset, please" */
    for (;;) {
        /* it takes a few cycles */
    }
}
