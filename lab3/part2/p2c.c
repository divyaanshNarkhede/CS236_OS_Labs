#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

// void handler(int signo, siginfo_t *info, void*) {
  
//   long user_ticks=info->si_utime;
//   long system_ticks=info->si_stime;

//   long tck=sysconf(_SC_CLK_TCK);

//   double user_time=(double)user_ticks/(double)tck;
//   double system_time=(double)system_ticks/(double)tck;

//   printf("System time: %f, User time: %f\n",system_time,user_time);
//   printf("Exit code: %d\n",info->si_status);

//   exit(0);
// }

// int main(int argc, char *argv[]) {

//   struct sigaction sa;
//   sa.sa_sigaction=&handler;
//   sigemptyset(&sa.sa_mask);
//   sa.sa_flags= SA_SIGINFO;

//   sigaction(SIGCHLD,&sa,NULL);

//   int pidi=fork();

//   if(pidi==0) {
//     execvp(argv[1],argv+1);
//     exit(0);
//   }
//   else {
//     printf("Command: ");
//     for(int i=1;i<argc;i++) {
//       printf("%s ",*(argv+i));
//     }
//     printf("\n");
//     while(1){}
//   }
//   return 0;
// }


volatile sig_atomic_t done = 0;

/* SIGCHLD handler */
void handler(int signo, siginfo_t *info, void *context) {
    pid_t pid;
    long clk_tck = sysconf(_SC_CLK_TCK);

    double user_time   = (double)info->si_utime / clk_tck;
    double system_time = (double)info->si_stime / clk_tck;

    /* Reap child safely */
    pid = waitpid(-1, NULL, WNOHANG);

    if (pid > 0) {
        /* Printing is NOT signal-safe, so just store info */
        printf("System time: %f, User time: %f\n",
               system_time, user_time);
        printf("Exit code: %d\n", info->si_status);
    }

    done = 1;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <command> [args...]\n", argv[0]);
        exit(1);
    }

    struct sigaction sa;
    sa.sa_sigaction = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;

    sigaction(SIGCHLD, &sa, NULL);

    pid_t pid = fork();

    if (pid == 0) {
        execvp(argv[1], argv + 1);
        perror("execvp failed");
        exit(1);
    }

    /* Parent prints command */
    printf("Command: ");
    for (int i = 1; i < argc; i++) {
        printf("%s ", argv[i]);
    }
    printf("\n");

    /* Wait for SIGCHLD */
    while (!done) {
        pause();
    }

    return 0;
}