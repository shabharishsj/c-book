#include <stdio.h>

static char sent[100];
static int sent_count;

static void send(char c)
{
    if (sent_count < (int)sizeof sent) {
        sent[sent_count] = c;
        sent_count++;
    }
}

static int my_write(const char *text, int length)
{
    for (int i = 0; i < length; i++) {
        if (text[i] == '\n') {
            send('\r');
        }
        send(text[i]);
    }
    return length;
}

int main(void)
{
    int result = my_write("on\n\noff", 7);

    printf("result %d, sent %d:", result, sent_count);
    for (int i = 0; i < sent_count; i++) {
        printf(" %02X", (unsigned)sent[i]);
    }
    printf("\n");
    return 0;
}
