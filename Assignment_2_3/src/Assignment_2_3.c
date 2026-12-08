#include <stdio.h>
#include <pthread.h>

int count = 0;
pthread_mutex_t lock;
void *fun(void *arg)
{
    int i;
    for(i = 0; i < 1000; i++)
    {
        pthread_mutex_lock(&lock);
        count++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main()
{
    pthread_t t1, t2;

    pthread_mutex_init(&lock, NULL);

    pthread_create(&t1, NULL, fun, NULL);
    pthread_create(&t2, NULL, fun, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Final Count = %d\n", count);

    pthread_mutex_destroy(&lock);

    return 0;
}
