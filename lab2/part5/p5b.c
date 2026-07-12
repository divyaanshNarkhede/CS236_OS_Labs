#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Usage: ./%s <input_file> <output_file>\n", argv[0]);
        return 1;
    }

    int input_fd, output_fd;

    // TODO: open input fd
    input_fd=open(argv[1],O_RDONLY);

    // TODO: open output fd
    output_fd=open(argv[2],O_RDWR | O_CREAT | O_TRUNC, S_IRWXU);

    // TODO: fork a child process
    int pid=fork();
    if (pid<0) {  // fork failed
        perror("fork failed");
        return 1;
    } else if (pid==0) {  // Child
        // TODO: replace stdin with input_fd
        dup2(input_fd,STDIN_FILENO);

        // TODO: replace stdout with output_fd
        dup2(output_fd,STDOUT_FILENO);

        close(input_fd);
        close(output_fd);

        // TODO: exec cat
        execlp("cat","cat",NULL);
        perror("Cat Failed");
        exit(1);
    } else {  // Parent
        // TODO: wait for child to finish
        wait(NULL);
        close(input_fd);
        close(output_fd);

    }

    return 0;
}
