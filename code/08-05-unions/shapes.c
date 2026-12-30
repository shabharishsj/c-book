#include <stdio.h>

enum shape_kind { SHAPE_CIRCLE, SHAPE_RECT };

struct shape {
    enum shape_kind kind;       /* says which member of the union is valid */
    union {
        struct { double radius; } circle;
        struct { double width; double height; } rect;
    } as;
};

static double shape_area(const struct shape *s)
{
    switch (s->kind) {
    case SHAPE_CIRCLE:
        return 3.14159265 * s->as.circle.radius * s->as.circle.radius;
    case SHAPE_RECT:
        return s->as.rect.width * s->as.rect.height;
    }
    return 0.0;
}

int main(void)
{
    const struct shape shapes[] = {
        {.kind = SHAPE_CIRCLE, .as.circle = {.radius = 2.0}},
        {.kind = SHAPE_RECT, .as.rect = {.width = 3.0, .height = 4.0}}
    };

    for (size_t i = 0; i < sizeof shapes / sizeof shapes[0]; i++) {
        printf("%.2f\n", shape_area(&shapes[i]));
    }
    return 0;
}
