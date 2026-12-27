#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <errno.h>

#define PULSE_CODE (_PULSE_CODE_MINAVAIL + 1)

typedef struct {
    char message[100];
} my_message;

typedef union {
    my_message msg;
    struct _pulse pulse;
} receive_data;

int main()
{
    name_attach_t *attach;
    receive_data data;
    int rcvid;

    attach = name_attach(NULL, "pulse_server7", 0);

    if (attach == NULL) {
        perror("name_attach");
        return EXIT_FAILURE;
    }

    printf("Pulse and Message Server Started\n");

    while (1) {
        rcvid = MsgReceive(attach->chid, &data,
                           sizeof(data), NULL);

        if (rcvid == -1) {
            perror("MsgReceive");
            continue;
        }

        if (rcvid == 0) {
            if (data.pulse.code == PULSE_CODE) {
                printf("Pulse Received: %d\n",
                       data.pulse.value.sival_int);
            }
        }
        else {
            printf("Message Received: %s\n",
                   data.msg.message);

            MsgReply(rcvid, EOK,
                     "Message Received",
                     sizeof("Message Received"));
        }
    }

    name_detach(attach, 0);

    return 0;
}
