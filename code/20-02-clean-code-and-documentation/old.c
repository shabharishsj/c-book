int calc(int t, int d, int f);

int calc(int t, int d, int f)
{
    int x = 0;
    if (f == 0) {
        if (t > 15) {
            if (d == 6 || d == 7) {
                x = 500;
            } else {
                x = (t - 15 + 29) / 30 * 80;
                if (x > 1200)
                    x = 1200;
            }
        }
    }
    return x;
}
