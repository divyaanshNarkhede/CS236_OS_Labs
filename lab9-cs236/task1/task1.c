#include<stdio.h>
#include<pthread.h>
#include<unistd.h>
#include<stdlib.h>
#include<sys/time.h>

int array_size, indices_per_thread;
int *A, *B, *C;
int threads_completed = 0;
int num_threads;

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

void* addArrays(void* arg){
    int start_index = *(int*)arg; // Pass this from the main thread
    // =============================================================
    // BEGIN YOUR CODE HERE
    // implement this function to perform addition of two arrays A and B, 
    // via multiple threads for their assigned indices and 
    // store the result in array C.

    for(int i=start_index; i<start_index+indices_per_thread;i++) {
        if(i<array_size) C[i]=A[i]+B[i];
    }

    pthread_mutex_lock(&lock);
    threads_completed++;
    if (threads_completed == num_threads) {
        pthread_cond_signal(&cond); // All threads are done with math, wake up main!
    }
    pthread_mutex_unlock(&lock);

    // =============================================================

    // execution time added to simulate other work for threads
    // the main thread need not wait so long to know that work is done here
    usleep(random()%1000000);  
   
    pthread_exit(NULL);
}

int main(int argc, char* argv[]){

    struct timeval start_time, end_time;

    if(argc != 4) {
        perror("usage: ./task1 <file_name1> <file_name2> <number_of_parallel_threads>");
        exit(0);
    }

    FILE *file1, *file2;
    file1 = fopen(argv[1], "r");
    file2 = fopen(argv[2], "r");
    if(file1 == NULL || file2 == NULL) {
        perror("Error opening the file");
        exit(0);
    }
    fscanf(file1, "%d", &array_size);
    fscanf(file2, "%d", &array_size);

    num_threads = atoi(argv[3]);

    A = malloc(array_size * sizeof(int));
    B = malloc(array_size * sizeof(int));
    C = malloc(array_size * sizeof(int));

    for (int i=0; i<array_size; i++) { 
        fscanf(file1, "%d", &A[i]);
        fscanf(file2, "%d", &B[i]);
    }

    fclose(file1);
    fclose(file2);

    gettimeofday(&start_time,NULL);
    // =============================================================
    // BEGIN YOUR CODE HERE
    // Create num_threads number of threads, each thread needs a start index
    // Use mutexes/condition variables where required
    // Calculate the sum in the main thread once all other threads have calculated
    // their totals
    // Print the total sum obtained and the execution time

    if (num_threads > array_size) num_threads = array_size; // IMP for ensuring no segmentation fault
    indices_per_thread = (array_size + num_threads - 1) / num_threads;
    
    /*
        pthread_t t[num_threads];
        int start_indices[num_threads];

        These are stack arrays.
        If num_threads is large (e.g., 100k or user input mistake):
        tack overflow → segmentation fault
        So create them on heap using malloc

    */

    pthread_t *t = malloc(num_threads * sizeof(pthread_t));
    int *start_indices = malloc(num_threads * sizeof(int));
    

    // Can also create a strcut comibing both t and start_indices
    // then use array of these structs

    for(int i = 0; i < num_threads; i++) {
        start_indices[i] = i*indices_per_thread;
        pthread_create(&t[i], NULL, addArrays, &start_indices[i]);
        /*
            we need each &start_indices to be different thats why we need to use array of start_indices instead
            of directly using a single start_index variable and changing it per loop (it would then require a lock as multiple threads are working on same address)
        */
    }

    // for(int i=0; i<num_threads; i++) {
    //     pthread_join(t[i], NULL);
    // }

    /*
        Puts the main thread to sleep until all your worker threads have finished calculating their parts of the array.
    */

    pthread_mutex_lock(&lock);
    while (threads_completed < num_threads) {
        pthread_cond_wait(&cond, &lock);
    }
    pthread_mutex_unlock(&lock);

    int sum=0;
    for(int i=0;i<array_size;i++) {
        sum+=C[i];
    }

    // =============================================================
    gettimeofday(&end_time,NULL);

    // elapsed time in micro-seconds
    double elapsed_time = (end_time.tv_sec - start_time.tv_sec) * 1000000.0 +
                          (end_time.tv_usec - start_time.tv_usec);
   

    // check if all threads have exited
    // clean up the synchronization primitives

    for(int i=0; i<num_threads; i++) {
        pthread_join(t[i], NULL);
    }

    printf("Total sum: %d\n", sum);
    printf("Execution time: %.2f microseconds\n", elapsed_time);

    free(A);free(B);free(C);free(t);free(start_indices);
    /*
        t and start_indices array doesnt require free if they are not created using malloc
        pthread_t t[num_threads];
        int start_indices[num_threads];
    */

    return 0;
}
