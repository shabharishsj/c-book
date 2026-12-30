#include "tools.h"

static const int rain[2000] = {4, 0, 7, 12};    /* the rest is 0 */

int celsius(int fahrenheit)
{
    return (fahrenheit - 32) * 5 / 9;
}

int rain_on_day(int day)
{
    return rain[day];
}

const char *help_text(void)
{
    return "a long help text that nobody ever asks for";
}
