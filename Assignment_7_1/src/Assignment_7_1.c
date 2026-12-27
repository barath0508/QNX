#include <stdio.h>
#include <stdlib.h>
#include <sys/neutrino.h>
#include <time.h>

#define PULSE_CODE (_PULSE_CODE_MINAVAIL + 1)

int main()
{
    int chid, coid;
    timer_t timer;
    struct sigevent event;
    struct itimerspec its;
    struct _pulse pulse;

    chid = ChannelCreate(0);

    if (chid == -1) {
        perror("ChannelCreate");
        return 1;
    }

    coid = ConnectAttach(0, 0, chid, _NTO_SIDE_CHANNEL, 0);

    if (coid == -1) {
        perror("ConnectAttach");
        return 1;
    }

    SIGEV_PULSE_INIT(&event, coid,
                     SIGEV_PULSE_PRIO_INHERIT,
                     PULSE_CODE, 100);

    if (timer_create(CLOCK_REALTIME, &event, &timer) == -1) {
        perror("timer_create");
        return 1;
    }

    its.it_value.tv_sec = 2;
    its.it_value.tv_nsec = 0;
    its.it_interval.tv_sec = 2;
    its.it_interval.tv_nsec = 0;

    timer_settime(timer, 0, &its, NULL);

    printf("Periodic Timer Started\n");

    while (1) {
        MsgReceivePulse(chid, &pulse, sizeof(pulse), NULL);

        if (pulse.code == PULSE_CODE) {
            printf("Timer Event Received: %d\n",
                   pulse.value.sival_int);
        }
    }

    return 0;
}
