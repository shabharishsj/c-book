#include <stdio.h>

enum kind { CIRCLE, RECTANGLE };

struct shape {
    enum kind kind;
};

struct circle {
    struct shape base;                  /* must be the first member */
    double radius;
};

struct rectangle {
    struct shape base;
    double width;
    double height;
};

static double area(const struct shape *s)
{
    switch (s->kind) {
    case CIRCLE: {
        const struct circle *c = (const struct circle *)s;

        return 3.14159 * c->radius * c->radius;
    }
    case RECTANGLE: {
        const struct rectangle *r = (const struct rectangle *)s;

        return r->width * r->height;
    }
    }
    return 0.0;
}

int main(void)
{
    struct circle c = {{CIRCLE}, 2.0};
    struct rectangle r = {{RECTANGLE}, 3.0, 4.0};

    printf("%.2f\n", area(&c.base));
    printf("%.2f\n", area(&r.base));
    return 0;
}
