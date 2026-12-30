#include <stdio.h>
#include <string.h>
#include <strings.h>

int main(void)
{
    char line[] = "a=1,b=2";
    char *outer = NULL;

    for (char *pair = strtok_r(line, ",", &outer); pair != NULL; pair = strtok_r(NULL, ",", &outer)) {
        char *inner = NULL;
        const char *name = strtok_r(pair, "=", &inner);
        const char *value = strtok_r(NULL, "=", &inner);

        printf("%s is %s\n", name, value);
    }
    printf("%d\n", strcasecmp("Yes", "YES") == 0);
    return 0;
}
