#include <stdio.h>

int main(void)
{
    constexpr int STEP = 7;
    unsigned _BitInt(3) counter = 0;

    for (int i = 0; i < 3; i++) {
        counter += STEP;
    }

    auto result = counter;

    printf("%u %zu\n", (unsigned int)result, sizeof result);
    return 0;
}
