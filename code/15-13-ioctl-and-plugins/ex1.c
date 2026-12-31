#include <dlfcn.h>
#include <stdio.h>

int main(void)
{
    void *a = dlopen("libm.so.6", RTLD_NOW);
    void *b = dlopen("libm.so.6", RTLD_NOW);
    void *c = dlopen("./no-such-library.so", RTLD_NOW);

    printf("%d\n", a != NULL);
    printf("%d\n", a == b);
    printf("%d\n", c != NULL);
    printf("%d\n", dlerror() != NULL);
    printf("%d\n", dlerror() != NULL);
    dlclose(b);
    dlclose(a);
    return 0;
}
