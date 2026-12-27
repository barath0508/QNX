#include <stdio.h>
#include <stdlib.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>

#define EVENT1 (_PULSE_CODE_MINAVAIL + 1)
#define EVENT2 (_PULSE_CODE_MINAVAIL + 2)
#define EVENT3 (_PULSE_CODE_MINAVAIL + 3)

int main()
{
    name_attach_t *attach;
    struct _pulse pulse;
    int rcvid;

    attach = name_attach(NULL, "event_server", 0);

    if (attach == NULL) {
        perror("name_attach");
        return EXIT_FAILURE;
    }

    printf("Event Server Started\n");

    while (1) {
        rcvid = MsgReceive(attach->chid, &pulse,
                           sizeof(pulse), NULL);

        if (rcvid == -1) {
            perror("MsgReceive");
            continue;
        }

        if (rcvid == 0) {
            switch (pulse.code) {

                case EVENT1:
                    printf("Event 1 Received: %d\n",
                           pulse.value.sival_int);
                    break;

                case EVENT2:
                    printf("Event 2 Received: %d\n",
                           pulse.value.sival_int);
                    break;

                case EVENT3:
                    printf("Event 3 Received: %d\n",
                           pulse.value.sival_int);
                    break;

                default:
                    printf("Unknown Event Received\n");
            }
        }
    }

    return 0;
}
