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
#define NVIC_PRIORITIES ((volatile uint8_t *)0xE000E400)
#define TICK_PRIORITY   (*(volatile uint8_t *)0xE000ED23)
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
enum { INPUT = 64 };
enum { THERMOMETER = 0x48, MEMORY = 0x50 };             /* I2C addresses */

_Static_assert(RING_SIZE_OK(INPUT), "INPUT must be a power of two");

/* Shared with the interrupt. */
static volatile uint32_t ms;
static volatile char input[INPUT];
static struct ring input_ring;          /* only with interrupts locked */

static bool on = true;

/* Survives a restart, but not a power failure. */
static struct note {
    uint32_t valid;
    struct board_past past;
} note __attribute__((section(".noinit")));

enum { NOTE_VALID = 0x7E57ED13 };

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

/* There is only one stack here, so the frame is always at msp. */
__attribute__((naked)) void fault(void);
__attribute__((naked)) void fault(void)
{
    __asm__ volatile ("mrs r0, msp\n\tb crashed");
}

struct board_past board_start(void)
{
    if (note.valid != NOTE_VALID) {     /* the power was off */
        note = (struct note){.valid = NOTE_VALID, .past = {.cause = CAUSE_POWER}};
    }
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON | RECEIVE_INTERRUPT;
    NVIC_PRIORITIES[0] = 64;            /* a character is lost after 87 us ... */
    TICK_PRIORITY = 128;                /* ... a tick only after 1 ms */
    NVIC_ISER = 1u << 0;                /* UART 0, receiving */
    SYSTICK_LOAD = CLOCK / 1000 - 1;
    SYSTICK_VALUE = 0;
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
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

/* Our board has no burner. Two lamps stand for the valve and the fan. */
static uint32_t gas_since;

void board_burner(bool fan, bool valve, bool spark)
{
    uint32_t before = LEDS;

    (void)spark;
    if (valve && !(before & LED_VALVE)) {
        gas_since = ms;
    }
    LEDS = (valve ? LED_VALVE : 0u) | (fan ? LED_FAN : 0u);
}

/* Played: it burns a moment after the valve was opened. */
bool board_flame(void)
{
    return (LEDS & LED_VALVE) && ms - gas_since >= FLAME_MS;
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
    restart(CAUSE_COMMAND, 0);
}
