#include <stdio.h>
#include <unistd.h>

int main() {
    int pid = 0;   // TODO: insert syscall here
    pid=getpid();
    int ppid = 0;  // TODO: insert syscall here
    ppid=getppid();

    printf("Process ID (PID): %d\n", pid);
    printf("Parent Process ID (PPID): %d\n", ppid);

    printf("Press Enter to continue...\n");
    getchar();

    printf("Running infinite loop. Press Ctrl+C to exit...\n");
    // TODO: insert infinite loop here
    while(1) {}
    return 0;
}
