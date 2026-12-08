#include <stdio.h>
#include <pthread.h>

int state = 0;

pthread_mutex_t lock;
pthread_cond_t cond;

void *fun(void *arg)
{
    pthread_mutex_lock(&lock);

    while(state == 0)
        pthread_cond_wait(&cond, &lock);

    printf("Worker: Running\n");

    state = 2;

    pthread_cond_signal(&cond);

    pthread_mutex_unlock(&lock);

    return NULL;
}

int main()
{
    pthread_t t;

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&cond, NULL);

    printf("State: IDLE\n");

    pthread_create(&t, NULL, fun, NULL);

    pthread_mutex_lock(&lock);

    state = 1;
    printf("State: RUNNING\n");

    pthread_cond_signal(&cond);

    while(state != 2)
        pthread_cond_wait(&cond, &lock);

    printf("State: COMPLETED\n");

    pthread_mutex_unlock(&lock);

    pthread_join(t, NULL);

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cond);

    return 0;
}
