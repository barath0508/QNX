#include <stdio.h>
#include <stdlib.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>

#define PULSE1 (_PULSE_CODE_MINAVAIL + 1)
#define PULSE2 (_PULSE_CODE_MINAVAIL + 2)
#define PULSE3 (_PULSE_CODE_MINAVAIL + 3)

int main()
{
    int coid;

    coid = name_open("pulse_server11", 0);

    if (coid == -1) {
        perror("name_open");
        return EXIT_FAILURE;
    }

    MsgSendPulse(coid, -1, PULSE1, 100);
    printf("Pulse 1 Sent\n");

    MsgSendPulse(coid, -1, PULSE2, 200);
    printf("Pulse 2 Sent\n");

    MsgSendPulse(coid, -1, PULSE3, 300);
    printf("Pulse 3 Sent\n");

    name_close(coid);

    return 0;
}
