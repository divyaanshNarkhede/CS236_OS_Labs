#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
  int pipe1[2]; // Parent -> Child
  int pipe2[2]; // Child -> Parent
  pid_t pid;
  char buffer[20];

  char* message1="Ping";
  char* message2="Pong";

  // 1. Initialize both pipes
  pipe(pipe1);
  pipe(pipe2);

  pid = fork();

  if (pid > 0) {

    close(pipe1[0]); // parent doesn't read from pipe1
    close(pipe2[1]); // parent doesn't write to pipe2

    // PARENT PROCESS
    // 2. Write "Ping" to pipe1
    int bytes_write=write(pipe1[1],message1,strlen(message1));
    // 6. Read response from pipe2
    int bytes_read=read(pipe2[0],buffer,sizeof(buffer));
    buffer[bytes_read]='\0';
    // 7. Print "[PID=process_id, PPID=parent_process_id] Parent received: ..." and close remaining ends
    printf("[PID=%d, PPID=%d] Parent received: %s\n",getpid(),getppid(),buffer);
    close(pipe1[1]);
    close(pipe2[0]);

  } else {

    close(pipe1[1]); // child doesn't write to pipe1
    close(pipe2[0]); // child doesn't read from pipe2

    // CHILD PROCESS
    // 3. Read "Ping" from pipe1
    int bytes_read=read(pipe1[0],buffer,sizeof(buffer));
    buffer[bytes_read]='\0';
    // 4. Print "[PID=process_id, PPID=parent_process_id] Child received: ..."
    printf("[PID=%d, PPID=%d] Child received: %s\n",getpid(),getppid(),buffer);
    // 5. Write "Pong" to pipe2 and close remaining ends
    int bytes_write=write(pipe2[1],message2,strlen(message2));
    close(pipe2[1]);
    close(pipe1[0]);
  }

  return 0;
}
