#include <stdio.h>

enum kind { KIND_WHOLE, KIND_REAL };

struct value {
    enum kind kind;
    union {
        int whole;
        double real;
    };
};

int main(void)
{
    struct value price = {.kind = KIND_WHOLE, .whole = 5};

    price.real = 2.5;
    if (price.kind == KIND_WHOLE) {
        printf("%d\n", price.whole);
    } else {
        printf("%.2f\n", price.real);
    }
    return 0;
}
