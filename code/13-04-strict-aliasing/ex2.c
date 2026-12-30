#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { KIND = 1, MESSAGE_SIZE = 9 };

struct message {
    uint32_t time;
    float value;
};

static bool read_message(const unsigned char *bytes, size_t size, struct message *m)
{
    if (size < MESSAGE_SIZE || bytes[0] != KIND) {
        return false;
    }
    memcpy(&m->time, bytes + 1, sizeof m->time);
    memcpy(&m->value, bytes + 5, sizeof m->value);
    return true;
}

static void show(const unsigned char *bytes, size_t size)
{
    struct message m = {0};

    if (read_message(bytes, size, &m)) {
        printf("time %u, value %.2f\n", (unsigned int)m.time, (double)m.value);
    } else {
        printf("not a message\n");
    }
}

int main(void)
{
    unsigned char bytes[MESSAGE_SIZE] = {KIND};
    uint32_t time = 1000;
    float value = 21.5f;

    memcpy(bytes + 1, &time, sizeof time);
    memcpy(bytes + 5, &value, sizeof value);
    show(bytes, sizeof bytes);
    show(bytes, 8);
    bytes[0] = 2;
    show(bytes, sizeof bytes);
    return 0;
}
