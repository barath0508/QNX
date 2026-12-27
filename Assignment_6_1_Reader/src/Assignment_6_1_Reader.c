#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main()
{
    int fd;
    char *ptr;

    fd = shm_open("/myshm", O_RDONLY, 0666);

    if (fd == -1) {
        perror("shm_open");
        return 1;
    }

    ptr = mmap(NULL, 100,
               PROT_READ,
               MAP_SHARED, fd, 0);

    if (ptr == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return 1;
    }

    printf("Data Read: %s\n", ptr);

    munmap(ptr, 100);
    close(fd);

    shm_unlink("/myshm");

    return 0;
}
