#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char slots[4][8];

static bool store(const char *request)
{
    const char *colon = strchr(request, ':');

    if (colon == NULL) {
        return false;
    }
    int slot = atoi(request);

    if (slot > 3) {
        return false;
    }
    strcpy(slots[slot], colon + 1);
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
        printf("[");
        printf(slots[i]);
        printf(i < 3 ? "] " : "]\n");
    }
    return 0;
}
