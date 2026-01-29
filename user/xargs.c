#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

#define BUF_SIZE 512

int
main(int argc, char *argv[])
{
    char *new_argv[MAXARG];
    char buf[BUF_SIZE];
    int new_argc, rc, n;

    new_argc = argc - 1;
    for (int i = 0; i < new_argc; i++) {
        new_argv[i] = argv[i + 1];
    }

    while (1) {
        n = 0;
        while ((rc = read(0, buf + n, sizeof(char))) > 0) {
            if (buf[n] == '\n') {
                break;
            }
            n++;
        }
        if (rc == 0) {
            break;
        }
        buf[n] = 0;
        new_argv[new_argc] = buf;
        new_argv[new_argc + 1] = 0;
        if (fork() == 0) {
            exec(argv[1], new_argv);
            exit(0);
        }
        wait(0);
    }
    exit(0);
}