#include "say.h"

int answer = 42;
int counter;

int main(void)
{
    say_number("answer", (uint32_t)answer);
    say_number("counter", (uint32_t)counter);
    return 0;
}
