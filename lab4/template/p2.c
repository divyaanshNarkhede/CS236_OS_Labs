#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include <stddef.h>

int main(int argc, char* argv[]) {
    
    // Write your code here
    int pid=fork();
    
    if(pid==0) {
        exit(0);
    }
    else {
        wait(0);
        printf("[parent]: my_pid: %d, child_pid: %d\n",getpid(),pid);
    }

    exit(0);
}
