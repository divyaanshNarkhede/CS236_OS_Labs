#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int lock = 0;      // USE ONLY THIS LOCK
int nthreads = 0;

int *thread_order = 0;
int *pids = 0;     // Added to track PIDs globally for priority assignment

void worker(int *arg)
{
    /* TODO: setup the worker thread */
    int tid = *arg;
    free(arg);
    
    futex(&lock, FUTEX_LOCK, 1);
    printf("[pid %d thread-%d] acquired lock\n", getpid(), tid);
    
    // Find this thread's index in the required order
    int curr_idx = -1;
    for(int i = 0; i < nthreads; i++) {
        if(thread_order[i] == tid) {
            curr_idx = i;
            break;
        }
    }
    
    // If there is a next thread, elevate its priority to 1 so the futex wakes it next
    if(curr_idx != -1 && curr_idx < nthreads - 1) {
        int next_tid = thread_order[curr_idx + 1];
        set_priority(pids[next_tid], 1); 
    }
    
    futex(&lock, FUTEX_UNLOCK, 3);
    exit(0);
}

int main(int argc, char *argv[])
{
    // DO NOT MODIFY THIS SECTION - START ///////////////////////////
    if (argc < 3) {
        printf("Usage: %s <nthreads> <thread_order[0]> ... <thread_order[nthreads-1]>\n",
               argv[0]);
        exit(1);
    }

    nthreads = atoi(argv[1]);

    if (nthreads <= 0) {
        printf("nthreads must be > 0\n");
        exit(1);
    }

    if (argc != nthreads + 2) {
        printf("Usage: %s <nthreads> <thread_order[0]> ... <thread_order[nthreads-1]>\n",
               argv[0]);
        exit(1);
    }

    thread_order = malloc(sizeof(int) * nthreads);

    for (int i = 0; i < nthreads; i++) {
        int tid = atoi(argv[i + 2]);
        thread_order[i] = tid;
    }

    // DO NOT MODIFY - END ///////////////////////////////////


    /* TODO: use the following print statements in your implementation */
    printf("[pid %d main] launching %d threads\n", getpid(), nthreads);
    printf("[pid %d main] thread order: ", getpid());
    for (int i = 0; i < nthreads; i++) {
        printf("%d", thread_order[i]);
        if (i != nthreads - 1)
            printf(" ");
    }
    printf("\n");

    futex(&lock, FUTEX_LOCK, 0);

    pids = malloc(sizeof(int) * nthreads);

    for (int i = 0; i < nthreads; i++) {
        int *arg = malloc(sizeof(int));
        *arg = i;
        void *stack = malloc(4096); 
        pids[i] = clone((void*)worker, (void*)arg, stack);
    }

    pause(100); // wait for threads to start and go to sleep

    // Set ONLY the first thread in the sequence to priority 1
    set_priority(pids[thread_order[0]], 1);

    printf("[pid %d main] waking thread-%d first\n", getpid(), thread_order[0]);

    futex(&lock, FUTEX_UNLOCK, 3);

    for (int i = 0; i < nthreads; i++) {
        join();
    }
    
    free(pids);

    printf("[pid %d main] all threads joined\n", getpid());

    free(thread_order);
    exit(0);
}
