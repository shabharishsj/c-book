#include <string.h>

void ask(char *text, size_t size);
void check(const char *text);

void login(void)
{
    char password[32];

    ask(password, sizeof password);
    check(password);
    memset(password, 0, sizeof password);       /* leave no traces */
}
