#include <stdio.h>

enum kind { KIND_COUNT, KIND_VOLTS, KIND_ERROR };

struct reading {
    enum kind kind;
    union {
        int count;
        double volts;
        const char *error;
    };
};

static void reading_print(struct reading r)
{
    switch (r.kind) {
    case KIND_COUNT:
        printf("%d\n", r.count);
        break;
    case KIND_VOLTS:
        printf("%.2f\n", r.volts);
        break;
    case KIND_ERROR:
        printf("%s\n", r.error);
        break;
    }
}

int main(void)
{
    struct reading r = {.kind = KIND_COUNT, .count = 12};

    reading_print(r);
    r = (struct reading){.kind = KIND_VOLTS, .volts = 3.75};
    reading_print(r);
    r = (struct reading){.kind = KIND_ERROR, .error = "sensor missing"};
    reading_print(r);
    return 0;
}
