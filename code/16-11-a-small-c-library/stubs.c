#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>
#include "say.h"

#define UART_DATA    (*(volatile uint32_t *)0x40004000)
#define UART_STATE   (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER (*(volatile uint32_t *)0x40004010)

/* State: bit 0 sender full, bit 1 a character has arrived.
   Control: bit 0 sender on, bit 1 receiver on. */
enum { SENDER_FULL = 1u << 0, RECEIVED = 1u << 1, BOTH_ON = 3 };

extern char heap_begin[];               /* from the linker script */
extern char heap_end[];

int _write(int file, const char *text, int length);
int _read(int file, char *text, int length);
void *_sbrk(ptrdiff_t bytes);
int _close(int file);
int _fstat(int file, struct stat *info);
int _isatty(int file);
int _lseek(int file, int offset, int from);
int _getpid(void);
int _kill(int process, int signal);
_Noreturn void _exit(int status);

/* 1. Sends characters. Returns how many. */
int _write(int file, const char *text, int length)
{
    (void)file;                         /* stdout and stderr: the same port */
    UART_DIVIDER = 217;                 /* 25 MHz / 115200 */
    UART_CONTROL = BOTH_ON;
    for (int i = 0; i < length; i++) {
        while (UART_STATE & SENDER_FULL) {
            /* wait until there is room */
        }
        UART_DATA = (unsigned char)text[i];
    }
    return length;
}

/* 2. Waits for characters, at most until the end of the line. */
int _read(int file, char *text, int length)
{
    int count = 0;

    (void)file;
    UART_DIVIDER = 217;
    UART_CONTROL = BOTH_ON;
    while (count < length) {
        while (!(UART_STATE & RECEIVED)) {
            /* wait until somebody types */
        }
        char c = (char)UART_DATA;

        if (c == '\r') {                /* what the Enter key sends */
            c = '\n';
        }
        text[count] = c;
        count++;
        if (c == '\n') {
            break;
        }
    }
    return count;
}

/* 3. Gives the heap more memory. Returns the beginning of the new piece. */
void *_sbrk(ptrdiff_t bytes)
{
    static char *next = heap_begin;
    char *piece = next;

    if (bytes > heap_end - next) {
        errno = ENOMEM;
        return (void *)-1;              /* this means: nothing left */
    }
    next += bytes;
    return piece;
}

/* There are no files here, only one line to a terminal. */
int _close(int file)
{
    (void)file;
    return -1;
}

int _fstat(int file, struct stat *info)
{
    (void)file;
    info->st_mode = S_IFCHR;            /* a device, not a file */
    return 0;
}

int _isatty(int file)
{
    (void)file;
    return 1;                           /* yes, a terminal */
}

int _lseek(int file, int offset, int from)
{
    (void)file;
    (void)offset;
    (void)from;
    return 0;
}

/* There are no processes either. Only the large newlib asks for these. */
int _getpid(void)
{
    return 1;
}

int _kill(int process, int signal)
{
    (void)process;
    (void)signal;
    errno = EINVAL;
    return -1;
}

/* The end of the program. A real device would start anew here. */
void _exit(int status)
{
    (void)status;
    stop();
    for (;;) {
        /* stop does not return */
    }
}
