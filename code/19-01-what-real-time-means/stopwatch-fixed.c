#include <stdio.h>

enum { DEADLINE = 5 };

int main(void)
{
    int due = 10;
    int end = 34;
    int response = end - due;

    printf("due at %d, response %d ms: %s\n", due, response, response <= DEADLINE ? "ok" : "LATE");
    return 0;
}
