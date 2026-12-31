#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: ex2 NAME X\n");
        return 2;
    }

    double x = strtod(argv[2], NULL);
    void *library = dlopen("libm.so.6", RTLD_NOW);
    double (*function)(double) = NULL;

    if (library == NULL) {
        fprintf(stderr, "%s\n", dlerror());
        return 1;
    }
    *(void **)&function = dlsym(library, argv[1]);
    if (function == NULL) {
        printf("%s: unknown\n", argv[1]);
        dlclose(library);
        return 1;
    }
    printf("%s(%g) = %.4f\n", argv[1], x, function(x));
    dlclose(library);
    return 0;
}
