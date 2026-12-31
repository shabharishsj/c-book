#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static char slots[4][8];

static bool store(const char *request)
{
    /* exactly one digit from 0 to 3, then the colon */
    if (request[0] < '0' || request[0] > '3' || request[1] != ':') {
        return false;
    }

    const char *text = request + 2;
    size_t length = strlen(text);
    int slot = request[0] - '0';

    if (length >= sizeof slots[0]) {
        return false;
    }
    memcpy(slots[slot], text, length + 1);
    return true;
}

int main(void)
{
    const char *requests[] = {"2:hello", "9:far away", "-1:below",
                              "1:much too long", "3:100%s"};

    for (int i = 0; i < 5; i++) {
        printf("%s -> %s\n", requests[i], store(requests[i]) ? "stored" : "refused");
    }
    for (int i = 0; i < 4; i++) {
        printf("[%s]%s", slots[i], i < 3 ? " " : "\n");
    }
    return 0;
}
