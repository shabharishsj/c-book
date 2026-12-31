#include <dlfcn.h>
#include <stdio.h>

static void call(void *library, const char *name, double x)
{
    double (*function)(double) = NULL;

    *(void **)&function = dlsym(library, name);
    if (function == NULL) {
        printf("%s: not found\n", name);
        return;
    }
    printf("%s(%.1f) = %.4f\n", name, x, function(x));
}

int main(void)
{
    void *library = dlopen("libm.so.6", RTLD_NOW);

    if (library == NULL) {
        printf("%s\n", dlerror());
        return 1;
    }
    call(library, "sqrt", 2.0);
    call(library, "cos", 0.0);
    call(library, "guess", 1.0);
    dlclose(library);
    return 0;
}
