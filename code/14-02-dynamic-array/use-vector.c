#include <stdio.h>
#include "vector.h"

struct reading {
    int sensor;
    double value;
};

int main(void)
{
    struct vector readings = vector_new(sizeof(struct reading));

    for (int i = 0; i < 20; i++) {
        struct reading r = {.sensor = i % 4, .value = 20.0 + i / 10.0};

        if (!vector_push(&readings, &r)) {
            return 1;
        }
    }

    const struct reading *last = vector_at(&readings, readings.count - 1);

    printf("%zu readings, the last: sensor %d, %.1f\n",
           readings.count, last->sensor, last->value);
    vector_free(&readings);
    return 0;
}
