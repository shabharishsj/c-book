#include <assert.h>
#include <stdio.h>
#include <string.h>

/* The lowest bit is "others may execute", the highest of the nine is "owner may read". */
static void rights_text(unsigned int rights, char text[10])
{
    static const char letters[] = "rwxrwxrwx";

    for (int i = 0; i < 9; i++) {
        text[i] = rights & (1u << (8 - i)) ? letters[i] : '-';
    }
    text[9] = '\0';
}

int main(void)
{
    char text[10] = "";

    rights_text(0644, text);
    assert(strcmp(text, "rw-r--r--") == 0);
    rights_text(0750, text);
    assert(strcmp(text, "rwxr-x---") == 0);
    rights_text(0, text);
    assert(strcmp(text, "---------") == 0);
    printf("All tests passed.\n");
    return 0;
}
