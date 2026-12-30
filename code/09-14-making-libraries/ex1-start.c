#include <stdio.h>
#include <string.h>

/* libshapes.so.1.0.1 -> shapes */
static void library_name(const char *file, char *name, size_t size)
{
    const char *begin = strncmp(file, "lib", 3) == 0 ? file + 3 : file;
    const char *end = strrchr(begin, '.');
    size_t length = end != NULL ? (size_t)(end - begin) : strlen(begin);

    snprintf(name, size, "%.*s", (int)length, begin);
}

int main(void)
{
    char name[32] = "";

    library_name("libshapes.a", name, sizeof name);
    printf("%s\n", name);
    library_name("libshapes.so.1.0.1", name, sizeof name);
    printf("%s\n", name);
    return 0;
}
