#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <errno.h>

typedef struct {
    char message[100];
} request;

int main()
{
    name_attach_t *attach;
    request msg;
    char reply[] = "Hello from Server";
    int rcvid;

    attach = name_attach(NULL, "my_server1", 0);

    if (attach == NULL) {
        perror("name_attach");
        return EXIT_FAILURE;
    }

    printf("Server Started\n");

    while (1) {
        rcvid = MsgReceive(attach->chid, &msg,
                           sizeof(msg), NULL);

        if (rcvid == -1) {
            perror("MsgReceive");
            continue;
        }

        printf("Client Message: %s\n", msg.message);

        MsgReply(rcvid, EOK, reply, sizeof(reply));
    }

    return 0;
}
