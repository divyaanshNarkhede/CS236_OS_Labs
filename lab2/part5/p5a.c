#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUFFER_SIZE 100

int main(int argc, char* argv[]) {
    char buf[BUFFER_SIZE + 1];
    int fd, n;
    long offset;

    if (argc != 3) {
        printf("Usage: %s <filename> <offset>\n", argv[0]);
        return 1;
    }

    fd=open(argv[1],O_RDONLY);
    offset=atoi(argv[2]);

    pid_t pid=fork();

    if(pid<0) {
        perror("fork failed");
        exit(-1);
    }
    else if(pid==0) {
        n=read(fd,buf,BUFFER_SIZE);
        buf[n] = '\0';
        printf("Child read: %s\n", buf);
        close(fd);
        exit(0);
    }
    else {
        lseek(fd,offset,SEEK_CUR);
        n=read(fd,buf,BUFFER_SIZE);
        buf[n] = '\0';
        printf("Parent read: %s\n", buf);
        wait(NULL);
        exit(0);
    }
    return 0;
}


// #include <fcntl.h>
// #include <stdio.h>
// #include <stdlib.h>
// #include <sys/wait.h>
// #include <unistd.h>

// #define BUFFER_SIZE 100

// int main(int argc, char* argv[]) {
//     char buf[BUFFER_SIZE + 1];
//     int fd, n;
//     long offset;

//     if (argc != 3) {
//         printf("Usage: %s <filename> <offset>\n", argv[0]);
//         return 1;
//     }

//     offset = atoi(argv[2]);

//     // TODO: open file fd for reading
//     int open_fd=open(argv[1],0);

//     // TODO: fork a child process
//     int pid=fork();

//     if (pid==0) {        // Child
//         sleep(5);  // wait for parent to read first

//         // TODO: read from fd into buf
//         n=read(open_fd,&buf,BUFFER_SIZE);


//         buf[n] = '\0';
//         printf("Child read: %s\n", buf);

//         // TODO: close fd
//         close(open_fd);
//     } else {  // Parent
//         // TODO: seek to offset in fd using lseek syscall
//         int loc=lseek(open_fd,offset,SEEK_SET);

//         // TODO: read from fd into buf
//         n=read(open_fd,&buf,BUFFER_SIZE);

//         buf[n] = '\0';
//         printf("Parent read: %s\n", buf);

//         wait(NULL);
//         // TODO: close fd
//         close(open_fd);
//     }

//     return 0;
// }
