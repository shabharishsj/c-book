#include <stdbool.h>
#include <stdio.h>

/* Writes FOLDER/libNAME.ENDING into out. false if there is no room. */
static bool make_path(char *out, size_t size, const char *folder,
                      const char *name, const char *ending)
{
    int length = snprintf(out, size, "%s/lib%s.%s", folder, name, ending);

    return length >= 0 && (size_t)length < size;
}

int main(void)
{
    const char *folders[] = {"lib", "/usr/lib", "/home/ada/projects/garden/lib"};
    const char *endings[] = {"so", "a"};
    char path[32] = "";

    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 2; k++) {
            if (make_path(path, sizeof path, folders[i], "shapes", endings[k])) {
                printf("%s\n", path);
            } else {
                printf("too long\n");
            }
        }
    }
    return 0;
}
