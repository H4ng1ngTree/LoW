#include <stdio.h>

#include "crt_syscall.h"

#include <windows.h>
#include "debug.h"

int main(int argc, char const *argv[])
{
    int fd = open(".\\test.txt", O_RDONLY, 0);

    char buf[256];
    read(fd, buf, sizeof(buf));
    printf("%s\n", buf);

    printf("pid = %d, ppid = %d\n", getpid(), getppid());
    printf("pwd = %s\n", getcwd(buf, sizeof(buf)));

    printf("Input: ");
    buf[read(0, buf, sizeof(buf))] = 0;
    printf("Input content: %s\n", buf);

    char* pfile = (char*)mmap(NULL, 10, PROT_READ, 0, fd, 0);
    printf("Map file: %s\n", pfile);
    munmap(pfile, 10);

    printf("dup fd: \n");
    int fd2 = dup(fd);
    lseek(fd2, 0, SEEK_SET);
    buf[read(fd2, buf, sizeof(buf))] = 0;
    printf("%s\n", buf);

    pid_t pid = fork();
    if (pid == 0) {
        printf("Child process: pid = %d, ppid = %d\n", getpid(), getppid());

        printf("Try use parent fd:\n");
        buf[0] = 0;
        lseek(fd, 0, SEEK_SET);
        buf[read(fd, buf, sizeof(buf))] = 0;
        printf("%s\n", buf);

        printf("Press Enter to continue...\n");
        getchar();

        int ret = execve("C:\\Windows\\system32\\calc.exe", NULL, NULL);

        exit(0);
    }
    if (pid != -1) {
        time_t starttime = time(NULL);
        printf("Fork success, pid = %d, time = %lld\n", pid, starttime);

        int wstatus;
        waitpid(pid, &wstatus, 0);
        time_t exittime = time(NULL);
        printf("Exitcode: %d, time = %lld, run %llds.\n", WEXITSTATUS(wstatus), exittime, exittime - starttime);
    }

    close(fd2);
    close(fd);

    return 0;
}
