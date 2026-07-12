#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>

int main(int argc, char *argv[]) {
    
    if (argc != 2) {
        printf("Usage: %s N\n", argv[0]);
        return 1;
    }

    int N = atoi(argv[1]);

    for(int i=0;i<N;i++) {
        pid_t pid=fork();

        if(pid<0) {
            perror("fork failed");
            exit(-1);
        }
        else if(pid==0) {
            printf("Level %d | Child PID: %d\n",i+1,getpid());
            if(i==N-1) {
                exit(1);
            }
            continue;
        }
        else {
            if(i!=0) {
                int status,id;
                id=wait(&status);
                if(WIFEXITED(status)) {
                    int k=WEXITSTATUS(status);
                    printf("Level %d | Child PID: %d | Exit Status: %d\n",i+1,id,k);
                    k*=2;
                    exit(k);
                }
            }
            else if(i==0) {
                printf("Root Parent: %d\n",getpid());
                int status,id;
                id=wait(&status);
                if(WIFEXITED(status)) {
                    int k=WEXITSTATUS(status);
                    printf("Level %d | Child PID: %d | Exit Status: %d\n",i+1,id,k);
                    k*=2;
                    printf("Parent(%d) returned Power: %d\n",getpid(),k);
                    exit(k);
                }
            }
        }
    }
}

// #include <stdio.h>
// #include <stdlib.h>
// #include <unistd.h>
// #include <sys/wait.h>
// #include <sys/types.h>

// int main(int argc, char *argv[]) {
    
//     if (argc != 2) {
//         printf("Usage: %s N\n", argv[0]);
//         return 1;
//     }

//     int N = atoi(argv[1]);
    
//     printf("Root Parent: %d\n", getpid());

//     for (int i = 0; i < N; i++) {
//         pid_t pid = fork();

//         if (pid < 0) {
//             perror("Fork failed");
//             exit(1);
//         } else if (pid > 0) {

//             printf("Level %d | Child PID: %d\n", i + 1, pid);

//             int status=-1;
//             wait(&status);

//             if(WIFEXITED(status)) {
//                 int child_status=WEXITSTATUS(status);
//                 int my_status=2* child_status;

//                 printf("Level %d | Child PID: %d | Exit Status: %d\n", i + 1, pid, child_status);

//                 if(i==0) {
//                     printf("Parent(%d) returned Power: %d\n", getpid(), my_status);
//                     return 0;
//                 }
//                 else {
//                     exit(my_status);

//                 }

//             }
//         }
//     }
//     exit(1);
// }