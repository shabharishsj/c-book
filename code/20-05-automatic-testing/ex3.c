#include <stdbool.h>
#include <stdio.h>

static int last_ticket = 0;

/* 1, 2, 3 ... up to 999, and then again 1. */
static int next_ticket(void)
{
    last_ticket = last_ticket == 999 ? 1 : last_ticket + 1;
    return last_ticket;
}

static bool test_first(void)
{
    last_ticket = 0;
    return next_ticket() == 1;
}

static bool test_second(void)
{
    last_ticket = 0;
    next_ticket();
    return next_ticket() == 2;
}

static bool test_after_999(void)
{
    last_ticket = 999;
    return next_ticket() == 1;
}

int main(void)
{
    bool (*const tests[])(void) = {test_first, test_second, test_after_999};

    for (int i = 0; i < 3; i++) {
        printf("%s\n", tests[i]() ? "ok" : "FAILED");
    }
    for (int i = 2; i >= 0; i--) {
        printf("%s\n", tests[i]() ? "ok" : "FAILED");
    }
    return 0;
}
