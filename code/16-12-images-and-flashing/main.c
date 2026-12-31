#include "say.h"

int answer = 42;

int main(void)
{
    say_number("answer", (uint32_t)answer);
    return 0;
}
