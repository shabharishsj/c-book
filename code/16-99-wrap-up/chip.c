#include <string.h>
#include "board.h"
#include "ring.h"

#define UART_DATA       (*(volatile uint32_t *)0x40004000)
#define UART_STATE      (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL    (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER    (*(volatile uint32_t *)0x40004010)
#define LEDS            (*(volatile uint32_t *)0x40028000)
#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD    (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VALUE   (*(volatile uint32_t *)0xE000E018)
#define RESET_CONTROL   (*(volatile uint32_t *)0xE000ED0C)

enum { SENDER_FULL = 1u << 0, RECEIVED = 1u << 1, BOTH_ON = 3 };
enum { CLOCK = 25000000, BAUD = 115200, LED0 = 1u << 0, END = 4 };
enum { INPUT = 64 };

_Static_assert(RING_SIZE_OK(INPUT), "INPUT must be a power of two");

/* Shared with the interrupt. */
static volatile uint32_t ms;
static volatile char input[INPUT];
static struct ring input_ring;          /* only with interrupts locked */

static bool on = true;

/* Nobody clears this at the start. After switching on, it contains anything. */
__attribute__((section(".noinit"))) static struct {
    uint32_t size;
    uint32_t check;
    unsigned char data[KEEP_MOST];
} kept;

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
    if (UART_STATE & RECEIVED) {
        char c = (char)UART_DATA;
        unsigned int place = 0;

        if (ring_put(&input_ring, INPUT, &place)) {
            input[place] = c;
        }
    }
}

void board_start(void)
{
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON;
    SYSTICK_LOAD = CLOCK / 1000 - 1;
    SYSTICK_VALUE = 0;
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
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

/* A simple check number. It must also notice a RAM full of zeros. */
static uint32_t check_of(uint32_t size)
{
    uint32_t check = 0x7E57 + size;

    for (uint32_t i = 0; i < size; i++) {
        check = check * 31 + kept.data[i];
    }
    return check;
}

void board_keep(const void *data, size_t size)
{
    if (size <= KEEP_MOST) {
        memcpy(kept.data, data, size);
        kept.size = size;
        kept.check = check_of(size);
    }
}

bool board_kept(void *data, size_t size)
{
    if (kept.size != size || size > KEEP_MOST || kept.check != check_of(size)) {
        return false;
    }
    memcpy(data, kept.data, size);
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
