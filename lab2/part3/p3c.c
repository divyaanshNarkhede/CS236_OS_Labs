#include <stdio.h>
#include <unistd.h>
#include<sys/wait.h>

int main() {
    // TODO: fork and complete if-else (copy from p3b.c)
    
    int pid=-1;

    pid=fork();

    if (pid<0) {
        printf("fork failed\n");
        return 1;
    } else if (pid==0) {  // Child
        // TODO: print (copy from p3b.c)
        printf("Child: %d | PPID: %d\n", getpid(), getppid());

        // TODO: sleep for 5 secs using sleep syscall
        sleep(10);

    } else {  // Parent
        // TODO: wait for user input before waiting for child
        getchar();

        // TODO: wait for child to terminate using wait syscall
        wait(NULL);

        // TODO: print (copy from p3b.c)
        printf("Parent: %d | Child PID: %d\n", getpid(), pid);
    }

    return 0;
}
