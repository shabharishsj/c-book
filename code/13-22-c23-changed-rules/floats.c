#include <float.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    double missing = NAN;

    printf("%.1f\n", fmax(1.0, missing));
    printf("%.1f\n", fabs(fmaximum(1.0, missing)));
    printf("%.1f\n", fmaximum_num(1.0, missing));
    printf("%d\n", DBL_NORM_MAX == DBL_MAX);
#ifdef __STDC_IEC_60559_BFP__
    printf("IEEE rules\n");
#endif
    return 0;
}
