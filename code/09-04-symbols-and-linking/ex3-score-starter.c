int points[2] = {0, 0};

static void score_add(int player, int count)
{
    points[player] += count;
}

int score_get(int player)
{
    return points[player];
}
