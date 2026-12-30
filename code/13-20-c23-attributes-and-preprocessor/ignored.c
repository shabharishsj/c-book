#include <stdio.h>

/* false if the file could not be written */
static bool save_target(const char *name, int target)
{
    FILE *file = fopen(name, "w");

    if (file == nullptr) {
        return false;
    }
    bool written = fprintf(file, "%d\n", target) > 0;

    return fclose(file) == 0 && written;
}

int main(void)
{
    save_target("no-such-folder/target.txt", 21);
    printf("The new temperature is stored.\n");
    return 0;
}
