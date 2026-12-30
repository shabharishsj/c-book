#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    if (setenv("CITY", "Paris", 1) != 0) {          /* 1: replace an old value */
        perror("setenv");
        return 1;
    }
    printf("in the program: %s\n", getenv("CITY"));
    return system("echo \"in a new program: $CITY\"") == 0 ? 0 : 1;
}
