#include <stdio.h>

enum kind { KIND_NUMBER, KIND_TEXT };

struct value {
    enum kind kind;
    union {
        long number;
        const char *text;
    };                          /* no name here */
};

static void value_print(const struct value *v)
{
    switch (v->kind) {
    case KIND_NUMBER:
        printf("%ld\n", v->number);
        break;
    case KIND_TEXT:
        printf("\"%s\"\n", v->text);
        break;
    }
}

int main(void)
{
    struct value a = {.kind = KIND_NUMBER, .number = 42};
    struct value b = {.kind = KIND_TEXT, .text = "forty-two"};

    value_print(&a);
    value_print(&b);
    a = b;
    value_print(&a);
    return 0;
}
