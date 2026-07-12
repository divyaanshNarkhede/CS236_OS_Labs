#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
  int N = 10;
  uint64 va = (uint64)&N; // the virtual address of n
  int id = fork();
  if (id < 0)
    exit(1);
  else if (id == 0)
  {
    // In child we want to see the virtual and physical address of n
    printf("Virtual address of Var N in child    %p\n", (void *)va);
    printf("Physical address on Var N in child   %p\n", (void *)va_to_pa(va));
  }
  else
  {
    // In parent we want to see the virtual and physical address of n
    int status;
    wait(&status);
    printf("Virtual address of Var N in parent   %p\n", (void *)va);
    printf("Physical address on Var N in parent  %p\n", (void *)va_to_pa(va));
  }
  exit(0);
}
