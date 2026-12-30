#ifndef CONVERT_H
#define CONVERT_H

#include <stdbool.h>

/* Turns a value from one unit into another one. */
typedef double Conversion(double value);

/* Adds a conversion, for example from "km" to "mile". Both names are copied.
   Returns false if the table is full, a name is too long (more than 15
   characters), or the pair exists already. */
bool convert_add(const char *from, const char *to, Conversion *function);

/* Returns false, and does not touch *result, if there is no such pair. */
bool convert(double value, const char *from, const char *to, double *result);

#endif
