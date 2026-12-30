#include <stdio.h>
#include <string.h>

bool ask_normal(void)
{
    char password[32] = "";
    bool right = fgets(password, sizeof password, stdin) != nullptr
                 && strcmp(password, "tulip\n") == 0;

    memset(password, 0, sizeof password);
    return right;
}

bool ask_explicit(void)
{
    char password[32] = "";
    bool right = fgets(password, sizeof password, stdin) != nullptr
                 && strcmp(password, "tulip\n") == 0;

    memset_explicit(password, 0, sizeof password);
    return right;
}
