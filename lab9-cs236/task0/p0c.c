#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

int total = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void* increment(void *arg) {
    // TODO: Increment total by x for 1 million times, where x is the argument passed to the thread.
    int* inc_addr=malloc(sizeof(int));
    *inc_addr=0; // set the value stored at address inc to 0

    for (int i = 0; i < 1000000; i++) {
        pthread_mutex_lock(&mutex);
        total+=*(int*)arg; // arg is(void*) so cast that address to (int*) and then see the value stored at that address
        *inc_addr+=*(int*)arg;
        pthread_mutex_unlock(&mutex);
    }
    // TODO: Return the total increment done by this thread (i.e., x * 1000000) as the thread's return value.
    return (void*)inc_addr;  // return pointer to the value incremented
}

int main() {
    // TODO: Create threads to run increment function with arguments 1, 2, 3, and 4 respectively.
    pthread_t t1,t2,t3,t4;

    // to store pointer to inc, we need pointers
    int* r1_addr=0;
    int* r2_addr=0;
    int* r3_addr=0;
    int* r4_addr=0;

    int a1=1;
    int a2=2;
    int a3=3;
    int a4=4;

    // TODO: Wait for all threads to finish and print the total value.
    pthread_create(&t1,NULL,increment,(void*)&a1); // provides pointer to the integers 1,2,3 and 4
    pthread_create(&t2,NULL,increment,(void*)&a2);
    pthread_create(&t3,NULL,increment,(void*)&a3);
    pthread_create(&t4,NULL,increment,(void*)&a4);

    pthread_join(t1,(void**)&r1_addr);  // stores address of inc in r1_addr
    pthread_join(t2,(void**)&r2_addr); 
    pthread_join(t3,(void**)&r3_addr); 
    pthread_join(t4,(void**)&r4_addr); 


    printf("Thread %d incremented total by %d\n", 1, *r1_addr);  // prints value stored at address r1_addr which is equivalent to printing *inc
    printf("Thread %d incremented total by %d\n", 2, *r2_addr);
    printf("Thread %d incremented total by %d\n", 3, *r3_addr);
    printf("Thread %d incremented total by %d\n", 4, *r4_addr);
    printf("Total: %d\n", total);

    free(r1_addr); // free the values stored at addresse r1_addr
    free(r2_addr);
    free(r3_addr);
    free(r4_addr);

    return 0;
}