#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>

#define PULSE_CODE (_PULSE_CODE_MINAVAIL + 1)

typedef struct {
    char message[100];
} my_message;

int main()
{
    int coid;
    my_message msg;
    char reply[100];

    coid = name_open("pulse_server7", 0);

    if (coid == -1) {
        perror("name_open");
        return EXIT_FAILURE;
    }

    strcpy(msg.message, "Hello from Client");

    if (MsgSend(coid, &msg, sizeof(msg),
                reply, sizeof(reply)) == -1) {
        perror("MsgSend");
        name_close(coid);
        return EXIT_FAILURE;
    }

    printf("Server Reply: %s\n", reply);

    if (MsgSendPulse(coid, -1, PULSE_CODE, 100) == -1) {
        perror("MsgSendPulse");
        name_close(coid);
        return EXIT_FAILURE;
    }

    printf("Pulse Sent: 100\n");

    name_close(coid);

    return 0;
}
