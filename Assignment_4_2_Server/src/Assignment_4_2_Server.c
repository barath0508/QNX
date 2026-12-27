#include <stdio.h>
#include <stdlib.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>

#define PULSE1 (_PULSE_CODE_MINAVAIL + 1)
#define PULSE2 (_PULSE_CODE_MINAVAIL + 2)
#define PULSE3 (_PULSE_CODE_MINAVAIL + 3)

int main()
{
    name_attach_t *attach;
    struct _pulse pulse;
    int rcvid;

    attach = name_attach(NULL, "pulse_server11", 0);

    if (attach == NULL) {
        perror("name_attach");
        return EXIT_FAILURE;
    }

    printf("Pulse Server Started\n");

    while (1) {
        rcvid = MsgReceive(attach->chid, &pulse,
                           sizeof(pulse), NULL);

        if (rcvid == -1) {
            perror("MsgReceive");
            continue;
        }

        if (rcvid == 0) {
            switch (pulse.code) {

                case PULSE1:
                    printf("Pulse 1 Received: %d\n",
                           pulse.value.sival_int);
                    break;

                case PULSE2:
                    printf("Pulse 2 Received: %d\n",
                           pulse.value.sival_int);
                    break;

                case PULSE3:
                    printf("Pulse 3 Received: %d\n",
                           pulse.value.sival_int);
                    break;

                default:
                    printf("Unknown Pulse Received\n");
            }
        }
    }

    return 0;
}
