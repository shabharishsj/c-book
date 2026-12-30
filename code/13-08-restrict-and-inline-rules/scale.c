void scale_plain(float *values, const float *factor, int n)
{
    for (int i = 0; i < n; i++) {
        values[i] *= *factor;
    }
}

void scale_promise(float *restrict values, const float *restrict factor, int n)
{
    for (int i = 0; i < n; i++) {
        values[i] *= *factor;
    }
}
