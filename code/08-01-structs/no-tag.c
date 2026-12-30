#include <stdio.h>

static const struct {
    const char *name;
    int days;
} months[] = {
    {"January", 31}, {"February", 28}, {"March", 31}
};

int main(void)
{
    int total = 0;

    for (size_t i = 0; i < sizeof months / sizeof months[0]; i++) {
        total += months[i].days;
    }
    printf("%s to %s: %d days\n", months[0].name, months[2].name, total);
    return 0;
}
