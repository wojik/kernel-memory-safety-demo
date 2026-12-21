#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#define IOCTL_ALLOC_OBJ   _IO('v', 1)
#define IOCTL_FREE_OBJ    _IO('v', 2)
#define IOCTL_OOB_WRITE   _IO('v', 3)
#define IOCTL_STACK_OVF   _IOW('v', 4, size_t)
#define IOCTL_STACK_PANIC _IOW('v', 5, size_t)

int main(int argc, char **argv) {
    int fd = open("/dev/vuln_mem", O_RDWR);
    char buf[32];
    if (fd < 0) { perror("open"); return 1; }

    int mode = argc > 1 ? atoi(argv[1]) : 1;
    if (mode == 1) {
        printf("[*] Test 1: Use-After-Free (KASAN)\n");
        ioctl(fd, IOCTL_ALLOC_OBJ);
        ioctl(fd, IOCTL_FREE_OBJ);
        read(fd, buf, sizeof(buf));
    } else if (mode == 2) {
        printf("[*] Test 2: Slab Out-of-Bounds (KASAN)\n");
        ioctl(fd, IOCTL_ALLOC_OBJ);
        ioctl(fd, IOCTL_OOB_WRITE);
    } else if (mode == 3) {
        printf("[*] Test 3: Stack Out-of-Bounds (KASAN)\n");
        ioctl(fd, IOCTL_STACK_OVF, 64);
    } else if (mode == 4) {
        printf("[*] Test 4: Stack Buffer Overflow -> Kernel Panic (Stack Protector)\n");
        ioctl(fd, IOCTL_STACK_PANIC, 32);
    }
    close(fd);
    return 0;
}
