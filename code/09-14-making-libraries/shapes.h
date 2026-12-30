#ifndef SHAPES_H
#define SHAPES_H

/* Areas in square units. All lengths must be 0 or more. */
double shapes_rectangle(double width, double height);
double shapes_circle(double radius);

/* The version of the library, as text. */
const char *shapes_version(void);

#endif
