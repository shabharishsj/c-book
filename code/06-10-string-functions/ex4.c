#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool is_valid(const char *mail)
{
    const char *at = strchr(mail, '@');

    if (at == NULL || at == mail || strrchr(mail, '@') != at) {
        return false;
    }

    const char *dot = strchr(at, '.');

    return dot != NULL && dot != at + 1;
}

int main(void)
{
    char mail[64] = "";

    printf("Mail: ");
    if (scanf("%63s", mail) != 1 || !is_valid(mail)) {
        printf("Not valid.\n");
        return 1;
    }

    const char *at = strchr(mail, '@');

    printf("user: %.*s\n", (int)(at - mail), mail);
    printf("host: %s\n", at + 1);
    return 0;
}
