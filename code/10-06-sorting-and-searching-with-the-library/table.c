#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct country {
    const char *code;
    const char *name;
};

/* Sorted by code! */
static const struct country countries[] = {
    {"AT", "Austria"}, {"BR", "Brazil"}, {"DE", "Germany"},
    {"IN", "India"}, {"JP", "Japan"}, {"KE", "Kenya"}
};

enum { COUNTRIES = sizeof countries / sizeof countries[0] };

static int compare_code(const void *key, const void *element)
{
    const char *code = key;
    const struct country *c = element;

    return strcmp(code, c->code);
}

static const char *country_name(const char *code)
{
    const struct country *found = bsearch(code, countries, COUNTRIES,
                                          sizeof countries[0], compare_code);

    return found != NULL ? found->name : "unknown";
}

int main(void)
{
    printf("IN: %s\n", country_name("IN"));
    printf("XX: %s\n", country_name("XX"));
    return 0;
}
