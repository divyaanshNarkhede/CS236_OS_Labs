#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void handler() {
  printf("You can't interrupt me :), PID: %d\n",getpid());
}

int main(int argc, char *argv[]) {
  /* TODO: implement logic here */
  signal(SIGINT,handler);

  fork();
  
  while(1) {}

  return 0;
}
