#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>

#define MY_PULSE (_PULSE_CODE_MINAVAIL + 2)

typedef struct {
    char data[100];
} message;

int main()
{
    int coid;
    message msg;
    char reply[100];

    coid = name_open("named_server", 0);

    if (coid == -1) {
        perror("name_open");
        return EXIT_FAILURE;
    }

    strcpy(msg.data, "Hello from Client");

    if (MsgSend(coid, &msg, sizeof(msg),
                reply, sizeof(reply)) == -1) {
        perror("MsgSend");
        name_close(coid);
        return EXIT_FAILURE;
    }

    printf("Server Reply: %s\n", reply);

    if (MsgSendPulse(coid, -1, MY_PULSE, 50) == -1) {
        perror("MsgSendPulse");
        name_close(coid);
        return EXIT_FAILURE;
    }

    printf("Pulse Sent: 50\n");

    name_close(coid);

    return 0;
}
