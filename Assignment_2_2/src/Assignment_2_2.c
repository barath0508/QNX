#include <stdio.h>
#include <pthread.h>

int a[10] = {1,2,3,4,5,6,7,8,9,10};

void *fun(void *arg)
{
    int n = *(int *)arg;
    int sum = 0;
    int i;

    for(i = n*5; i < (n+1)*5; i++)
        sum += a[i];

    printf("Thread %d Sum = %d\n", n+1, sum);

    return NULL;
}

int main()
{
    pthread_t t[2];
    int i, id[2];

    for(i = 0; i < 2; i++)
    {
        id[i] = i;
        pthread_create(&t[i], NULL, fun, &id[i]);
    }

    for(i = 0; i < 2; i++)
        pthread_join(t[i], NULL);

    printf("All threads completed\n");

    return 0;
}
