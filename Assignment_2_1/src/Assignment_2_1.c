#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int i;
    pid_t pid;

    for(i = 0; i < 3; i++)
    {
        pid = fork();

        if(pid == 0)
        {
            printf("Child PID: %d\n", getpid());
            printf("Parent PID: %d\n", getppid());
            return 0;
        }
    }
    printf("Parent PID: %d\n", getpid());
    sleep(5);

    while(wait(NULL) > 0);

    printf("Parent terminated\n");

    return 0;
}
