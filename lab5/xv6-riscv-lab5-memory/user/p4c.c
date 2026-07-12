#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
    int pid = getpid();
    int upid = ugetpid();

    printf("PID from getpid() : %d\n", pid);
    printf("PID from ugetpid(): %d\n", upid);
    
    exit(0);
}
