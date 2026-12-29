# Planted faults

Every example here is wrong on purpose. The check script must report all of them;
tools/selftest.py makes sure that it does. Never run this file with --fill.

## The four faults that SPEC.md asks for

```c file=wrong-output.c
#include <stdio.h>

int main(void)
{
    printf("4\n");
    return 0;
}
```

```output for=wrong-output.c
5
```

```c file=warning.c
int main(void)
{
    int unused = 1;
    return 0;
}
```

```c file=endless.c
int main(void)
{
    volatile int go = 1;

    while (go) {
    }
    return 0;
}
```

```c file=undefined.c quiet
#include <limits.h>
#include <stdio.h>

int main(void)
{
    volatile int big = INT_MAX;

    printf("%d\n", big + 1);
    return 0;
}
```

## More faults

```c file=endless-print.c
#include <stdio.h>

int main(void)
{
    volatile int go = 1;

    while (go) {
        printf("again\n");
    }
    return 0;
}
```

```c file=uninitialised.c quiet
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    volatile int count = 1;
    int *p = malloc(2 * sizeof *p);

    if (p == NULL) {
        return 1;
    }
    p[0] = 1;
    if (p[count] == 12345) {
        printf("odd\n");
    }
    free(p);
    return 0;
}
```

```c file=leak.c
#include <stdlib.h>

int main(void)
{
    char *volatile p = malloc(10);

    p = NULL;
    return p != NULL;
}
```

```c file=wrong-status.c
int main(void)
{
    return 3;
}
```

```c file=blank.c
#include <stdio.h>

int main(void)
{
    puts("x");
    return 0;
}
```

```output for=blank.c
```

```c file=not-shown.c
#include <stdio.h>

int main(void)
{
    puts("x");
    return 0;
}
```

```c file=silent-broken.c broken
#include <stdio.h>

int main(void)
{
    int n;
    printf("%s\n", n);
    return 0;
}
```

```output for=silent-broken.c tool=valgrind match="nothing like this"
```

```c file=compiles.c should-fail
int main(void)
{
    return 0;
}
```

```c file=race.c threads std=gnu17 varying-output quiet
#include <pthread.h>
#include <stdio.h>

static int n;

static void *work(void *arg)
{
    for (int i = 0; i < 1000; i++) {
        n++;
    }
    return arg;
}

int main(void)
{
    pthread_t t;

    if (pthread_create(&t, NULL, work, NULL) != 0) {
        return 1;
    }
    work(NULL);
    pthread_join(t, NULL);
    printf("%d\n", n > 0);
    return 0;
}
```

```c file=steps.c
int main(void)
{
    int a = 3;
    a = 4;
    return a - 4;
}
```

```step-through for=steps.c vars="a"
4 | Wrong value on purpose. | a = 9
```

```console
$ echo hello
goodbye
```

::: exercise 1 The starter already works
```c file=ex1-starter.c starter
#include <stdio.h>

int main(void)
{
    puts("done");
    return 0;
}
```

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    puts("done");
    return 0;
}
```

```output for=ex1.c
done
```
:::
:::
