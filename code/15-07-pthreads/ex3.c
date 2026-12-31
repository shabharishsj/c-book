#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int balance = 200;
static int paid = 0;

static bool withdraw(int amount)
{
    bool possible = false;

    pthread_mutex_lock(&lock);
    if (balance >= amount) {
        balance -= amount;
        paid++;
        possible = true;
    }
    pthread_mutex_unlock(&lock);
    return possible;
}

static void *customer(void *argument)
{
    (void)argument;
    for (int i = 0; i < 5; i++) {
        withdraw(30);
    }
    return NULL;
}

int main(void)
{
    pthread_t a;
    pthread_t b;

    if (pthread_create(&a, NULL, customer, NULL) != 0
        || pthread_create(&b, NULL, customer, NULL) != 0) {
        return 1;
    }
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    printf("%d times paid out, %d left\n", paid, balance);
    return 0;
}
