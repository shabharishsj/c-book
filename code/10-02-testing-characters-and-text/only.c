#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool only_from(const char *text, const char *set)
{
    return text[0] != '\0' && text[strspn(text, set)] == '\0';
}

int main(void)
{
    printf("%d\n", only_from("2027-02-03", "0123456789-"));
    printf("%d\n", only_from("3. Feb. 2027", "0123456789-"));
    printf("%d\n", only_from("", "0123456789-"));
    return 0;
}
