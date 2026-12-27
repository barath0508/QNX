#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[])
{
    struct timespec ts;
    time_t t;
    struct tm *tm_info;

    if (argc == 3 && strcmp(argv[1], "set") == 0) {
        ts.tv_sec = atol(argv[2]);
        ts.tv_nsec = 0;

        if (clock_settime(CLOCK_REALTIME, &ts) == -1) {
            perror("clock_settime");
            return 1;
        }

        printf("System Time Updated Successfully\n");
    }

    if (clock_gettime(CLOCK_REALTIME, &ts) == -1) {
        perror("clock_gettime");
        return 1;
    }

    t = ts.tv_sec;
    tm_info = localtime(&t);

    printf("Current System Time: %s", asctime(tm_info));

    return 0;
}
