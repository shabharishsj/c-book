#ifndef COUNTER_H
#define COUNTER_H

int count_calls(void)
{
    static int n = 0;

    n++;
    return n;
}

#endif
