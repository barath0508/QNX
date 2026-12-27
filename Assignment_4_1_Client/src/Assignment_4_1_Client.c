#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <sys/uio.h>

struct message {
    char data1[50];
    char data2[50];
};

int main()
{
    int coid;
    struct message msg;
    char reply[100];

    struct iovec send_parts[2];
    struct iovec receive_parts[1];

    coid = name_open("iov_server", 0);

    if (coid == -1) {
        perror("name_open");
        return EXIT_FAILURE;
    }

    strcpy(msg.data1, "Hello");
    strcpy(msg.data2, "QNX Client");

    SETIOV(send_parts, &msg.data1, sizeof(msg.data1));
    SETIOV(send_parts + 1, &msg.data2, sizeof(msg.data2));

    SETIOV(receive_parts, reply, sizeof(reply));

    if (MsgSendv(coid, send_parts, 2,
                 receive_parts, 1) == -1) {
        perror("MsgSendv");
        name_close(coid);
        return EXIT_FAILURE;
    }

    printf("Server Reply: %s\n", reply);

    name_close(coid);

    return 0;
}
