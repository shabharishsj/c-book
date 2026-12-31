#include <stdio.h>
#include <string.h>

#include "core_json.h"

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        printf("%d  %s\n", JSON_Validate(argv[i], strlen(argv[i])), argv[i]);
    }
    return 0;
}
