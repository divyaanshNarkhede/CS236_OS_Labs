#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>

// void handler() {
//   int wpid=-1;
//   int status=-1;
//   while(wpid=wait(&status)>0) {
//     printf("Child Reaped. Child PID: %d\n",wpid);
//   }
//   exit(0);
// }

// int main(int argc, char *argv[]) {

//   signal(SIGCHLD, handler);
  
//   int pid1=fork();

//   if(pid1==0) {
//     printf("PID: %d\n",getpid());
//     sleep(2);
//     exit(0);
//   }

//   int pid2=fork();

//   if(pid2==0) {
//     printf("PID: %d\n",getpid());
//     sleep(2);
//     exit(0);
//   }


//   if(pid1>0 && pid2>0) {
//     sleep(5);
//     while(1){}
//   }
//   return 0;
// }

void sigchld_handler(int sig) {
    pid_t pid;

    /* Reap ALL exited children */
    while ((pid = waitpid(-1, NULL, WNOHANG)) > 0) {
        printf("Reaped child PID: %d\n", pid);
    }
}

int main() {
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;

    sigaction(SIGCHLD, &sa, NULL);

    /* Fork first child */
    if (fork() == 0) {
        printf("Child 1 PID: %d\n", getpid());
        sleep(2);
        exit(0);
    }

    /* Fork second child */
    if (fork() == 0) {
        printf("Child 2 PID: %d\n", getpid());
        sleep(2);
        exit(0);
    }

    /* Parent */
    sleep(5);

    printf("Parent entering infinite loop (PID: %d)\n", getpid());

    while (1) {
        pause();
    }

    return 0;
}
