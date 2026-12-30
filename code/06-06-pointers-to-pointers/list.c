#include <stdio.h>

int main(void)
{
    const char *planets[] = {"Mercury", "Venus", "Earth", "Mars"};
    size_t count = sizeof planets / sizeof planets[0];

    for (size_t i = 0; i < count; i++) {
        printf("%zu. %s\n", i + 1, planets[i]);
    }
    planets[1] = "Morning star";
    printf("%s, %c\n", planets[1], planets[2][0]);
    return 0;
}
