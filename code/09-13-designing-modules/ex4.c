#include "ex4-article.h"
#include "ex4-bill.h"

int main(void)
{
    enum { MAX = 20 };
    struct article articles[MAX];
    size_t count = 0;

    while (count < MAX && article_read(&articles[count])) {
        count++;
    }
    bill_print(articles, count);
    return 0;
}
