#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char *whole = strdup("pumpkin");
    char *piece = strndup("pumpkin", 4);

    if (whole != nullptr && piece != nullptr) {
        printf("%s %s\n", whole, piece);
    }
    free(whole);
    free(piece);
    return 0;
}
