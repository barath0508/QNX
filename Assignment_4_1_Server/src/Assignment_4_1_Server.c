#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/iomsg.h>
#include <sys/dispatch.h>
#include <sys/uio.h>
#include <errno.h>

int main()
{
    name_attach_t *attach;
    struct _msg_info info;
    struct _xtype {
        char data1[50];
        char data2[50];
    } msg;

    char reply[] = "Hello from Server";
    struct iovec rparts[2];
    struct iovec sparts[1];
    int rcvid;

    attach = name_attach(NULL, "iov_server", 0);

    if (attach == NULL) {
        perror("name_attach");
        return EXIT_FAILURE;
    }

    printf("IOV Server Started\n");

    while (1) {
        rcvid = MsgReceive(attach->chid, &msg,
                           sizeof(msg), &info);

        if (rcvid == -1) {
            perror("MsgReceive");
            continue;
        }

        printf("Message Part 1: %s\n", msg.data1);
        printf("Message Part 2: %s\n", msg.data2);

        SETIOV(sparts, reply, sizeof(reply));

        MsgReplyv(rcvid, EOK, sparts, 1);
    }

    return 0;
}
