#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

void
sieve(int readfd)
{
    int pnum, pid, num;
    int p[2];

    if (read(readfd, &pnum, sizeof(int)) == 0) {
        close(readfd);
        exit(0);
    }
    printf("prime %d\n", pnum);
    
    pipe(p);

    pid = fork();
    if (pid < 0) {
        fprintf(2, "primes: fork error\n");
        exit(1);
    }

    if (pid == 0) {
        close(p[1]);
        close(readfd);
        sieve(p[0]);
    } else {
        close(p[0]);
        while (read(readfd, &num, sizeof(int)) > 0) {
            if (num % pnum != 0) {
                write(p[1], &num, sizeof(int));
            }
        }
        close(p[1]);
        close(readfd);
        wait(0);
        exit(0);
    }
}

int
main()
{
    int p[2];
    int pid;

    pipe(p);

    pid = fork();
    if (pid < 0) {
        fprintf(2, "primes: fork error\n");
        exit(1);
    }

    if (pid == 0) {
        close(p[1]);
        sieve(p[0]);
    } else {
        close(p[0]);
        for (int i = 2; i <= 35; i++) {
            write(p[1], &i, sizeof(int));
        }
        close(p[1]);
    }
    wait(0);
    exit(0);
}