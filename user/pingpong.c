#include "kernel/types.h"
#include "user/user.h"

int
main ()
{
    int pid, cpid;
    int pc[2], pp[2];
    
    pipe(pc);
    pipe(pp);
    cpid = fork();
    if (cpid == 0) {
        pid = getpid();
        char buf[2];
        close(pp[1]);
        close(pc[0]);
        read(pp[0], buf, 1);
        close(pp[0]);
        printf("%d: received ping\n", pid);
        write(pc[1], "a", 1);
        close(pc[1]);
        exit(0);
    } else {
        pid = getpid();
        char buf[2];
        close(pp[0]);
        close(pc[1]);
        write(pp[1], "a", 1);
        close(pp[1]);
        read(pc[0], buf, 1);
        printf("%d: received pong\n", pid);
        close(pc[0]);
    }
    wait(0);
    exit(0);
}