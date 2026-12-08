#include <stdio.h>
#include <pthread.h>

char a[1000];

pthread_mutex_t lock;

void *fun(void *arg)
{
    int n = *(int *)arg;
    int i;

    pthread_mutex_lock(&lock);

    for(i = n*250; i < (n+1)*250; i++)
        a[i] = n+1;

    printf("Thread %d completed\n", n+1);

    pthread_mutex_unlock(&lock);

    return NULL;
}

int main()
{
    pthread_t t[4];
    int i, id[4];

    pthread_mutex_init(&lock, NULL);

    for(i = 0; i < 4; i++)
    {
        id[i] = i;
        pthread_create(&t[i], NULL, fun, &id[i]);
    }

    for(i = 0; i < 4; i++)
        pthread_join(t[i], NULL);

    printf("All 4 threads completed\n");

    pthread_mutex_destroy(&lock);

    return 0;
}
