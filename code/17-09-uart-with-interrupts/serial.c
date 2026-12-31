#include "serial.h"

struct uart {
    volatile uint32_t data;
    volatile uint32_t state;
    volatile uint32_t control;
    volatile uint32_t interrupts;       /* bit 0: sent, bit 1: received. w1c */
    volatile uint32_t divider;
};

#define UART0 ((struct uart *)0x40004000)
#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)

enum { FULL = 1u << 0 };                                /* state */
enum { SENT = 1u << 0, RECEIVED = 1u << 1 };            /* interrupts */
enum { SENDER_ON = 1u << 0, RECEIVER_ON = 1u << 1, SENDER_INTERRUPT = 1u << 2,
       RECEIVER_INTERRUPT = 1u << 3 };                  /* control */
enum { SIZE = 64 };                                     /* a power of two */

struct ring {
    volatile char bytes[SIZE];
    volatile uint32_t in;               /* only the side that puts in */
    volatile uint32_t out;              /* only the side that takes out */
};

static struct ring received;            /* handler puts in, main takes out */
static struct ring to_send;             /* main puts in, handler takes out */
static volatile uint32_t lost;
static volatile bool sending;

static bool put(struct ring *r, char c)
{
    uint32_t in = r->in;

    if (in - r->out == SIZE) {
        return false;
    }
    r->bytes[in % SIZE] = c;
    r->in = in + 1;                     /* only now can the other side see it */
    return true;
}

static bool take(struct ring *r, char *c)
{
    uint32_t out = r->out;

    if (out == r->in) {
        return false;
    }
    *c = r->bytes[out % SIZE];
    r->out = out + 1;
    return true;
}

void uart0_receive(void);
void uart0_receive(void)
{
    UART0->interrupts = RECEIVED;       /* delete the flag first */
    if (!put(&received, (char)UART0->data)) {
        lost++;
    }
}

/* The next byte, or the end. Only with interrupts locked, or in the handler. */
static void send_next(void)
{
    char c = 0;

    sending = take(&to_send, &c);
    if (sending) {
        UART0->data = (unsigned char)c;
    }
}

void uart0_send(void);
void uart0_send(void)
{
    UART0->interrupts = SENT;
    send_next();
}

void serial_start(uint32_t clock, uint32_t baud)
{
    UART0->control = 0;
    UART0->divider = (clock + baud / 2) / baud;
    UART0->control = SENDER_ON | RECEIVER_ON | SENDER_INTERRUPT | RECEIVER_INTERRUPT;
    NVIC_ISER = 1u << 0 | 1u << 1;      /* the numbers of both interrupts */
}

size_t serial_write(const char *text, size_t length)
{
    size_t done = 0;
    uint32_t locked = 0;

    while (done < length && put(&to_send, text[done])) {
        done++;
    }
    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (locked) : : "memory");
    if (!sending) {
        send_next();                    /* start the chain */
    }
    __asm__ volatile ("msr primask, %0" : : "r" (locked) : "memory");
    return done;
}

bool serial_read(char *c)
{
    return take(&received, c);
}

uint32_t serial_lost(void)
{
    return lost;
}

void serial_flush(void)
{
    while (sending) {
        /* the handler works */
    }
}
