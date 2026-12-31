#include <stdio.h>
#include <string.h>

enum { PLACES = 4, LENGTH = 16 };

static const char *ring[PLACES];
static int count;

static void send(const char *text)
{
    ring[count] = text;
    count++;
}

int main(void)
{
    char buffer[LENGTH];

    snprintf(buffer, sizeof buffer, "door open");
    send(buffer);
    snprintf(buffer, sizeof buffer, "%d degrees", 21);
    send(buffer);
    snprintf(buffer, sizeof buffer, "alarm off");
    send(buffer);
    for (int i = 0; i < count; i++) {
        printf("%s\n", ring[i]);
    }
    return 0;
}
