#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct value {
    int is_text;
    union {
        long number;
        char *text;     /* owned if is_text */
    };
};

int main(void)
{
    struct value v = {.is_text = 1};

    v.text = malloc(6);
    if (v.text == NULL) {
        return 1;
    }
    strcpy(v.text, "Hello");
    printf("%s\n", v.text);

    v = (struct value){.is_text = 0, .number = 7};
    printf("%ld\n", v.number);
    return 0;
}
