#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// Array of 3 semaphores to control the order
sem_t s[3];
int N;

void worker(int *arg) {
    int id = *arg;
    free(arg); // Free the memory allocated in main

    for (int i = 0; i < N; i++) {
        // 1. Wait for our specific semaphore to become 1
        sem_down(&s[id]);
        
        // 2. Print the required message
        printf("T-%d: hello\n", id);
        
        // 3. Signal the NEXT thread in the ring
        // (0 signals 1), (1 signals 2), (2 signals 0)
        sem_up(&s[(id + 1) % 3]);
    }
    
    exit(0);
}

int main(int argc, char *argv[]) {
    // Handle command-line arguments [cite: 138, 143]
    if (argc < 2) {
        printf("Usage: p4 N\n");
        exit(1);
    }
    
    N = atoi(argv[1]);

    // Initialize semaphores [cite: 140]
    // Only thread 0 gets a '1' to start. The others start at '0' and must wait.
    sem_init(&s[0], 1); 
    sem_init(&s[1], 0);
    sem_init(&s[2], 0);

    // Create the 3 threads [cite: 135]
    for (int i = 0; i < 3; i++) {
        int* arg = malloc(sizeof(int));
        *arg = i;
        create_thread(worker, arg); 
    }

    // Wait for all 3 threads to join before exiting
    for (int i = 0; i < 3; i++) {
        join();
    }

    exit(0);
}