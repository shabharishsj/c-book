#include "diary.h"

int main(void)
{
    const struct reading morning = {.hour = 8, .degrees = 21};

    print_reading(&morning);
    return 0;
}
