/* BROKEN - do not copy: the waiting time is missing. */
#include <stdio.h>

enum { DEADLINE = 5 };

int main(void)
{
    int due = 10;
    int begin = 33;
    int end = 34;
    int response = end - begin;

    printf("due at %d, response %d ms: %s\n", due, response, response <= DEADLINE ? "ok" : "LATE");
    return 0;
}
