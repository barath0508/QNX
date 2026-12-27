#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main()
{
    int fd;
    char *ptr;

    fd = shm_open("/myshm", O_CREAT | O_RDWR, 0666);

    if (fd == -1) {
        perror("shm_open");
        return 1;
    }

    ftruncate(fd, 100);

    ptr = mmap(NULL, 100,
               PROT_READ | PROT_WRITE,
               MAP_SHARED, fd, 0);

    if (ptr == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return 1;
    }

    strcpy(ptr, "Hello from Shared Memory");

    printf("Data Written: %s\n", ptr);

    munmap(ptr, 100);
    close(fd);

    return 0;
}
