#include <stdio.h>

/* The level of the wire at this time, in microseconds. One character at 0. */
static int wire(unsigned char c, double t, double bit)
{
    int number = (int)(t / bit);

    if (t < 0 || number > 8) {
        return 1;                               /* quiet, or the stop bit */
    }
    return number == 0 ? 0 : c >> (number - 1) & 1;
}

static void receive(unsigned char c, double sender, double receiver)
{
    double sent = 1e6 / sender;                 /* length of a bit */
    double read = 1e6 / receiver;
    unsigned int result = 0;

    for (int i = 0; i < 8; i++) {
        result |= (unsigned)wire(c, (i + 1.5) * read, sent) << i;
    }
    printf("sent at %6.0f, read at %6.0f: 0x%02X%s\n", sender, receiver, result,
           wire(c, 9.5 * read, sent) ? "" : "  framing error");
}

int main(void)
{
    receive('H', 9600, 9600);
    receive('H', 9600, 9800);                   /* 2 percent */
    receive('H', 9600, 10300);                  /* 7 percent */
    receive('H', 9600, 4800);
    receive('H', 4800, 9600);
    return 0;
}
