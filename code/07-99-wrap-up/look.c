#include <stdio.h>
#include <string.h>

static void dump(const void *data, size_t size)
{
    const unsigned char *p = data;

    for (size_t i = 0; i < size; i++) {
        printf("%02x%s", (unsigned int)p[i], i % 8 == 7 || i + 1 == size ? "\n" : " ");
    }
}

int main(void)
{
    int numbers[3] = {1, -1, 1000};
    char name[8] = "Zoë";
    double tenth = 0.1;
    const char *text = "Hello";

    printf("three int:\n");
    dump(numbers, sizeof numbers);
    printf("a text in an array:\n");
    dump(name, sizeof name);
    printf("0.1 as a double:\n");
    dump(&tenth, sizeof tenth);
    printf("a pointer:\n");
    dump(&text, sizeof text);
    return 0;
}
