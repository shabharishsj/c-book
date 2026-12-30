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

static struct value make_hello(void)
{
    struct value v = {.is_text = 1};

    v.text = malloc(6);
    if (v.text != NULL) {
        strcpy(v.text, "Hello");
    }
    return v;
}

int main(void)
{
    struct value v = make_hello();

    printf("%s\n", v.text != NULL ? v.text : "(no memory)");

    v = (struct value){.is_text = 0, .number = 7};
    printf("%ld\n", v.number);
    return 0;
}
