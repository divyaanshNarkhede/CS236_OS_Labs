#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include <stddef.h>

int main(int argc, char* argv[]) {
    if (argc != 2)
        printf("Usage: p1 <filename>\n");
    else
        printf("%s\n", argv[1]);

    // Write your code here
    int pid=fork();
    
    if(pid==0) {
        close(0);
        printf("[child]: my_pid: %d, file_content: ",getpid());
        char** args=argv;
        args[0]="cat";
        exec("cat",args);
        exit(0);
    }
    else {
        wait(0);
        printf("[parent]: my_pid: %d, child_pid: %d\n",getpid(),pid);
    }

    exit(0);
}
