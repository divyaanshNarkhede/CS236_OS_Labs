#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

int main() {
  int p1_to_p2[2]; // Pipe: Parent -> Child 1
  int p2_to_p3[2]; // Pipe: Child 1 -> Child 2
  int p3_to_p1[2]; // Pipe: Child 2 -> Parent

  pid_t pid1, pid2;
  int num;

  // 1. take num input from command line
  printf("Enter a Number: ");
  scanf("%d",&num);


  pid1=-1;
  pid2=-1;

  // 2. Create all three pipes
  pipe(p1_to_p2);
  pipe(p2_to_p3);
  pipe(p3_to_p1);

  // 3. Create first child process (Child 1)

  pid1=fork();

  if(pid1<0) {
    perror("fork failed");
    exit(-1);
  }
  else if(pid1==0) {

    close(p1_to_p2[1]);
    close(p2_to_p3[0]);
    close(p3_to_p1[0]);
    close(p3_to_p1[1]);


    int a=0;
    int bytes_read=read(p1_to_p2[0],&a,sizeof(int));
    printf("Child 1 received: %d\n",a);
    a*=2;
    int bytes_write=write(p2_to_p3[1],&a,sizeof(int));
    close(p1_to_p2[0]);
    close(p2_to_p3[1]);
    exit(0);

  }

  // 4. Create second child process (Child 2)
  pid2=fork();

  if(pid2<0) {
    perror("fork failed");
    exit(-1);
  }
  else if(pid2==0) {

    close(p1_to_p2[0]);
    close(p1_to_p2[1]);
    close(p2_to_p3[1]);
    close(p3_to_p1[0]);


    int a=0;
    int bytes_read=read(p2_to_p3[0],&a,sizeof(int));
    printf("Child 2 received: %d\n",a);
    a*=2;
    int bytes_write=write(p3_to_p1[1],&a,sizeof(int));
    close(p2_to_p3[0]);
    close(p3_to_p1[1]);
    exit(0);

  }

  // ---- Parent Process (Process 1) ----
  // - Send integer to Child 1
  // - Read final result from Child 2
  // - Print the result

  if(pid1>0 && pid2>0) {

    close(p1_to_p2[0]);
    close(p2_to_p3[0]);
    close(p2_to_p3[1]);
    close(p3_to_p1[1]);

    int bytes_write=write(p1_to_p2[1],&num,sizeof(int));
    int a=0;
    int bytes_read=read(p3_to_p1[0],&a,sizeof(int));
    printf("Parent received: %d\n",a);
    
    close(p1_to_p2[1]);
    close(p3_to_p1[0]);
  }

  return 0;
}
