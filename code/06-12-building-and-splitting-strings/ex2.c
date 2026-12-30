#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool format_money(char *to, size_t size, long cents)
{
    const char *sign = cents < 0 ? "-" : "";
    long amount = cents < 0 ? -cents : cents;
    int needed = snprintf(to, size, "%s%ld.%02ld", sign, amount / 100, amount % 100);

    return needed >= 0 && (size_t)needed < size;
}

int main(void)
{
    char s[8] = "";

    assert(format_money(s, sizeof s, 1205) && strcmp(s, "12.05") == 0);
    assert(format_money(s, sizeof s, 7) && strcmp(s, "0.07") == 0);
    assert(format_money(s, sizeof s, -50) && strcmp(s, "-0.50") == 0);
    assert(format_money(s, sizeof s, 999999) && strcmp(s, "9999.99") == 0);
    assert(!format_money(s, sizeof s, 1000000));
    printf("All tests passed.\n");
    return 0;
}
