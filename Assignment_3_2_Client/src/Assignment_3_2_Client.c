#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>

typedef struct {
    char message[100];
} request;

int main()
{
    int coid;
    request msg;
    char reply[100];

    coid = name_open("my_server1", 0);

    if (coid == -1) {
        perror("name_open");
        return EXIT_FAILURE;
    }

    strcpy(msg.message, "Hello from Client");

    MsgSend(coid, &msg, sizeof(msg),
            reply, sizeof(reply));

    printf("Server Reply: %s\n", reply);

    name_close(coid);

    return 0;
}
