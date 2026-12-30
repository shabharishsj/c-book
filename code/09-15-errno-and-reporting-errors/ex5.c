#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { READINGS = 3, ATTEMPTS = 3 };

enum sensor_result { SENSOR_OK, SENSOR_TIMEOUT, SENSOR_BROKEN };

struct sensor {
    const char *next;           /* the answers that are still to come */
};

/* Asks once. *value is changed only for SENSOR_OK. */
static enum sensor_result sensor_ask(struct sensor *s, int *value)
{
    const char *answer = s->next;
    size_t length = strcspn(answer, ",");

    s->next += length;
    if (*s->next == ',') {
        s->next++;
    }
    if (sscanf(answer, "OK %d", value) == 1) {
        return SENSOR_OK;
    }
    if (length == 7 && strncmp(answer, "TIMEOUT", 7) == 0) {
        return SENSOR_TIMEOUT;
    }
    return SENSOR_BROKEN;
}

/* Tries again after a timeout, up to ATTEMPTS times. */
static enum sensor_result sensor_read(struct sensor *s, int *value)
{
    enum sensor_result result = SENSOR_TIMEOUT;

    for (int i = 0; i < ATTEMPTS && result == SENSOR_TIMEOUT; i++) {
        result = sensor_ask(s, value);
    }
    return result;
}

int main(int argc, char *argv[])
{
    struct sensor sensor = {.next = argc > 1 ? argv[1] : ""};
    int value = 0;
    bool have_value = false;

    for (int i = 1; i <= READINGS; i++) {
        switch (sensor_read(&sensor, &value)) {
        case SENSOR_OK:
            have_value = true;
            printf("reading %d: %d\n", i, value);
            break;
        case SENSOR_TIMEOUT:
            if (have_value) {
                printf("reading %d: %d (old)\n", i, value);
            } else {
                printf("reading %d: none\n", i);
            }
            break;
        case SENSOR_BROKEN:
            fflush(stdout);
            fprintf(stderr, "sensor is broken\n");
            return 1;
        }
    }
    return 0;
}
