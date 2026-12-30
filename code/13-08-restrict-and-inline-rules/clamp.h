#ifndef CLAMP_H
#define CLAMP_H

/* A template for all files. The real function is in clamp.c. */
inline int clamp(int x, int low, int high)
{
    return x < low ? low : x > high ? high : x;
}

#endif
