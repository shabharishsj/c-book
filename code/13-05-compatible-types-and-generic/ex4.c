#include <stdio.h>

enum value_kind { VALUE_INT, VALUE_REAL, VALUE_TEXT };

struct value {
    enum value_kind kind;
    union {
        long long number;
        double real;
        const char *text;
    };
};

static struct value value_from_int(long long x)
{
    return (struct value){.kind = VALUE_INT, .number = x};
}

static struct value value_from_real(double x)
{
    return (struct value){.kind = VALUE_REAL, .real = x};
}

static struct value value_from_text(const char *x)
{
    return (struct value){.kind = VALUE_TEXT, .text = x};
}

#define VALUE(x) _Generic((x),     \
    int: value_from_int,           \
    long: value_from_int,          \
    long long: value_from_int,     \
    float: value_from_real,        \
    double: value_from_real,       \
    char *: value_from_text,       \
    const char *: value_from_text)(x)

static void value_print(const struct value *v)
{
    switch (v->kind) {
    case VALUE_INT:
        printf("%lld", v->number);
        break;
    case VALUE_REAL:
        printf("%g", v->real);
        break;
    case VALUE_TEXT:
        printf("\"%s\"", v->text);
        break;
    }
}

int main(void)
{
    const struct value list[] = {VALUE(1), VALUE(2.5), VALUE("three"), VALUE(4000000000)};
    size_t count = sizeof list / sizeof list[0];

    printf("[");
    for (size_t i = 0; i < count; i++) {
        printf("%s", i == 0 ? "" : ", ");
        value_print(&list[i]);
    }
    printf("]\n");
    return 0;
}
