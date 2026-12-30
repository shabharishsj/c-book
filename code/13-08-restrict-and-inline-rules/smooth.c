/* Each value becomes the average of itself and the next one. */
void smooth(int *restrict out, const int *restrict in, int n)
{
    for (int i = 0; i + 1 < n; i++) {
        out[i] = (in[i] + in[i + 1]) / 2;
    }
}
