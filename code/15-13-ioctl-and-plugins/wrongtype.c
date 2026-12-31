#include <dlfcn.h>
#include <stdio.h>

int main(void)
{
    void *library = dlopen("libm.so.6", RTLD_NOW);
    double (*power)(double) = NULL;             /* wrong: pow needs two */

    if (library == NULL) {
        return 1;
    }
    *(void **)&power = dlsym(library, "pow");
    if (power != NULL) {
        printf("%s\n", power(2.0) == 8.0 ? "8" : "not 8, and nobody has warned me");
    }
    dlclose(library);
    return 0;
}
