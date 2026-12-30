#include <float.h>
#include <stdio.h>

int main(void)
{
    printf("reliable digits:  float %d, double %d\n", FLT_DIG, DBL_DIG);
    printf("largest value:    float %e, double %e\n", FLT_MAX, DBL_MAX);
    printf("smallest normal:  float %e, double %e\n", FLT_MIN, DBL_MIN);
    printf("step above 1.0:   float %e, double %e\n", FLT_EPSILON, DBL_EPSILON);
    return 0;
}
