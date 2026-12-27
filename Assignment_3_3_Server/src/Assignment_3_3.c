#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <errno.h>

#define MY_PULSE (_PULSE_CODE_MINAVAIL + 2)

typedef struct {
    char data[100];
} message;

typedef union {
    message msg;
    struct _pulse pulse;
} receive_data;

int main()
{
    name_attach_t *attach;
    receive_data data;
    int rcvid;

    attach = name_attach(NULL, "named_server", 0);

    if (attach == NULL) {
        perror("name_attach");
        return EXIT_FAILURE;
    }

    printf("Named Channel Server Started\n");

    while (1) {
        rcvid = MsgReceive(attach->chid, &data,
                           sizeof(data), NULL);

        if (rcvid == -1) {
            perror("MsgReceive");
            continue;
        }

        if (rcvid == 0) {
            if (data.pulse.code == MY_PULSE) {
                printf("Pulse Received: %d\n",
                       data.pulse.value.sival_int);
            }
        }
        else {
            printf("Message Received: %s\n",
                   data.msg.data);

            MsgReply(rcvid, EOK,
                     "Server Reply",
                     sizeof("Server Reply"));
        }
    }

    name_detach(attach, 0);

    return 0;
}
