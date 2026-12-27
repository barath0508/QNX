#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>

volatile sig_atomic_t count = 0;

void timer_handler(int sig)
{
    count++;

    printf("Timer: %d seconds\n", count);

    if (count >= 10) {
        printf("10 seconds completed. Process terminated.\n");
        exit(0);
    }
}

int main()
{
    timer_t timer;
    struct sigevent event;
    struct itimerspec its;

    signal(SIGALRM, timer_handler);

    event.sigev_notify = SIGEV_SIGNAL;
    event.sigev_signo = SIGALRM;

    if (timer_create(CLOCK_REALTIME, &event, &timer) == -1) {
        perror("timer_create");
        return 1;
    }

    its.it_value.tv_sec = 1;
    its.it_value.tv_nsec = 0;
    its.it_interval.tv_sec = 1;
    its.it_interval.tv_nsec = 0;

    timer_settime(timer, 0, &its, NULL);

    printf("Process Started\n");

    while (1) {
        pause();
    }

    return 0;
}
