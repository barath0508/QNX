#include <stdio.h>
#include <stdlib.h>
#include <sys/neutrino.h>
#include <time.h>
#include <unistd.h>

#define PULSE_CODE (_PULSE_CODE_MINAVAIL + 1)

int main()
{
    int chid, coid;
    struct sigevent event;
    struct _pulse pulse;
    timer_t timer;
    struct itimerspec time;

    chid = ChannelCreate(0);

    if (chid == -1) {
        perror("ChannelCreate");
        return 1;
    }

    coid = ConnectAttach(0, 0, chid,
                         _NTO_SIDE_CHANNEL, 0);

    if (coid == -1) {
        perror("ConnectAttach");
        return 1;
    }

    SIGEV_PULSE_INIT(&event, coid,
                     SIGEV_PULSE_PRIO_INHERIT,
                     PULSE_CODE, 1);

    if (timer_create(CLOCK_REALTIME, &event, &timer) == -1) {
        perror("timer_create");
        return 1;
    }

    time.it_value.tv_sec = 2;
    time.it_value.tv_nsec = 0;
    time.it_interval.tv_sec = 2;
    time.it_interval.tv_nsec = 0;

    timer_settime(timer, 0, &time, NULL);

    printf("IST Simulation Started\n");
    printf("Waiting for Timer Interrupt...\n");

    while (1) {
        if (MsgReceivePulse(chid, &pulse,
                            sizeof(pulse), NULL) == -1) {
            perror("MsgReceivePulse");
            continue;
        }

        if (pulse.code == PULSE_CODE) {
            printf("Interrupt Notification Received\n");
            printf("Interrupt Handled by IST\n");
        }
    }

    return 0;
}
