#include <stdio.h>
#include <stdlib.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>

#define EVENT1 (_PULSE_CODE_MINAVAIL + 1)
#define EVENT2 (_PULSE_CODE_MINAVAIL + 2)
#define EVENT3 (_PULSE_CODE_MINAVAIL + 3)

int main()
{
    int coid;

    coid = name_open("event_server", 0);

    if (coid == -1) {
        perror("name_open");
        return EXIT_FAILURE;
    }

    MsgSendPulse(coid, -1, EVENT1, 100);
    printf("Event 1 Sent\n");

    MsgSendPulse(coid, -1, EVENT2, 200);
    printf("Event 2 Sent\n");

    MsgSendPulse(coid, -1, EVENT3, 300);
    printf("Event 3 Sent\n");

    name_close(coid);

    return 0;
}
