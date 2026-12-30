#include <stdio.h>
#include "shapes.h"

int main(void)
{
    double lawn = shapes_rectangle(12.0, 8.0) - shapes_circle(2.0);

    printf("shapes %s\n", shapes_version());
    printf("lawn without the pond: %.1f\n", lawn);
    return 0;
}
