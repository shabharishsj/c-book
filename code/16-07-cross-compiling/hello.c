#include "say.h"

const char greeting[] = "Hello from the chip\n";
int answer = 42;
int counter;

int main(void)
{
    say(greeting);
    counter++;
    say_number("answer", (uint32_t)answer);
    say_number("counter", (uint32_t)counter);
    return 0;
}
