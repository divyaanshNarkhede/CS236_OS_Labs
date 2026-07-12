#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>

// void handler() {
//   int pid=wait(NULL);
//   printf("Child Reaped. Child PID: %d\n",pid);
//   exit(0);
// }

// int main(int argc, char *argv[]) {

//   signal(SIGCHLD, handler);
  
//   int pidi=fork();

//   if(pidi==0) {
//     sleep(3);
//     exit(0);
//   }
//   else {
//     while(1){}
//   }
//   return 0;
// }

volatile sig_atomic_t child_done = 0;

/* SIGCHLD handler */
void sigchld_handler(int sig) {
    pid_t pid;
    char buf[64];
    int len = 0;

    /* Reap child without blocking */
    pid = waitpid(-1, NULL, WNOHANG);

    if (pid > 0) {
        /* Convert PID to string (signal-safe) */
        char num[20];
        int i = 0;

        while (pid > 0) {
            num[i++] = (pid % 10) + '0';
            pid /= 10;
        }

        while (i--) {
            buf[len++] = num[i];
        }
        buf[len++] = '\n';

        write(STDOUT_FILENO, "Child reaped. PID: ", 19);
        write(STDOUT_FILENO, buf, len);

        /* Tell main() we're done */
        child_done = 1;
    }
}

int main() {
    /* Register SIGCHLD handler */
    signal(SIGCHLD, sigchld_handler);

    if (fork() == 0) {
        /* Child */
        sleep(3);
        exit(0);
    }

    /* Parent waits until child is reaped */
    while (!child_done) {
        pause();
    }

    /* Parent exits cleanly */
    return 0;
}
