#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>

int main() {
    pid_t pid1, pid2;

    // --- 1. Create First Child (Short Sleep) ---
    pid1 = fork();

    if (pid1 < 0) {
        perror("Fork 1 failed");
        return 1;
    }

    if (pid1 == 0) {
        // CHILD 1: Exits normally after 2 seconds
        printf("Child 1 (PID: %d) created. Sleeping 2s (will exit normally).\n", getpid());
        sleep(2);
        exit(0); 
    }

    // --- 2. Create Second Child (Long Sleep) ---
    // Note: We call fork() again from the parent
    pid2 = fork();

    if (pid2 < 0) {
        perror("Fork 2 failed");
        return 1;
    }

    if (pid2 == 0) {
        // CHILD 2: Sleeps 30s so you have time to kill it manually
        printf("Child 2 (PID: %d) created. Sleeping 30s (wait for kill signal).\n", getpid());
        sleep(30);
        exit(0);
    }

    // --- 3. Parent Logic (Non-blocking Monitor) ---
    printf("Parent (PID: %d) waiting for children to exit...\n", getpid());

    int status;
    int children_active = 2; // We are tracking 2 children

    while (children_active > 0) {
        // Check for ANY child (-1) without blocking (WNOHANG)
        pid_t result = waitpid(-1, &status, WNOHANG);

        if (result == 0) {
            // Result 0 means children are alive, but none have exited yet.
            printf("Parent: %d | No child to reap, parent continues...\n", getpid());
            sleep(1); // Sleep briefly to avoid spamming the terminal too fast
        } 
        else if (result > 0) {
            // Result > 0 means a child finished! 'result' is the PID.
            children_active--; 
            
            // Check HOW it finished
            if (WIFEXITED(status)) {
                printf("Parent: %d | Reaped child (PID): %d\n", getpid(), result);
                printf("Child exited normally. Exit code = %d\n", WEXITSTATUS(status));
            } 
            else if (WIFSIGNALED(status)) {
                printf("Parent: %d | Reaped child (PID): %d\n", getpid(), result);
                printf("Child killed by signal %d\n", WTERMSIG(status));
            }
        } 
        else {
            perror("waitpid error");
            break;
        }
    }

    printf("Parent: %d | No more children to reap! Parent exited\n", getpid());
    return 0;
}