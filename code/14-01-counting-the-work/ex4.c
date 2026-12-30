#include <math.h>
#include <stdio.h>
#include <string.h>

/* The number of steps for n elements, or 0 if the class is unknown. */
static double steps(const char *class_name, double n)
{
    if (strcmp(class_name, "1") == 0) {
        return 1.0;
    }
    if (strcmp(class_name, "log") == 0) {
        return log2(n);
    }
    if (strcmp(class_name, "n") == 0) {
        return n;
    }
    if (strcmp(class_name, "nlog") == 0) {
        return n * log2(n);
    }
    if (strcmp(class_name, "n2") == 0) {
        return n * n;
    }
    if (strcmp(class_name, "n3") == 0) {
        return n * n * n;
    }
    return 0.0;
}

int main(void)
{
    char class_name[20] = "";
    double n = 0.0;
    double ms = 0.0;
    double m = 0.0;

    while (scanf("%19s %lf %lf %lf", class_name, &n, &ms, &m) == 4) {
        double before = steps(class_name, n);

        if (before == 0.0) {
            printf("unknown class\n");
        } else {
            printf("%.1f ms\n", ms * steps(class_name, m) / before);
        }
    }
    return 0;
}
