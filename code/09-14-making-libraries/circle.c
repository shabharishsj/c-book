#include "shapes.h"

static const double pi = 3.14159265358979;

double shapes_circle(double radius)
{
    return pi * radius * radius;
}

const char *shapes_version(void)
{
    return "1.0.0";
}
