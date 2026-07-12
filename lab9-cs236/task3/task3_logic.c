#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

/* ── Core task element ── */
struct element {
    long execution_time;
};

/* ── Thread-safe circular queue per CPU ── */
struct cpu_queue {
    struct element *buf;
    int head, tail, size, capacity;
    pthread_mutex_t mutex;
    pthread_cond_t  has_work;
};

/* ── Globals ── */
int num_cpus;
int max_queue_size;
char input_file[256];
volatile int is_running = 1;

struct cpu_queue *queues;

/* ── Queue Helpers ── */
int q_push(struct cpu_queue *q, long exec_time) {
    if (q->size == q->capacity) return 0; // Queue full
    q->buf[q->tail].execution_time = exec_time;
    q->tail = (q->tail + 1) % q->capacity;
    q->size++;
    return 1;
}

int q_pop(struct cpu_queue *q, struct element *out) {
    if (q->size == 0) return 0; // Queue empty
    *out = q->buf[q->head];
    q->head = (q->head + 1) % q->capacity;
    q->size--;
    return 1;
}

/* ── Producer Thread ── */
void *producer(void *arg) {
    FILE *f = fopen(input_file, "r");
    if (!f) exit(1);

    long total_batches;
    fscanf(f, "%ld", &total_batches);

    int rr_cpu = 0; // Round-robin tracker

    while (total_batches--) {
        long num_tasks, exec_time, next_arrival;
        fscanf(f, "%ld %ld %ld", &num_tasks, &exec_time, &next_arrival);

        for (long i = 0; i < num_tasks; i++) {
            struct cpu_queue *q = &queues[rr_cpu];

            pthread_mutex_lock(&q->mutex);
            if (q_push(q, exec_time)) {
                pthread_cond_signal(&q->has_work); // Wake up CPU if it was sleeping
            }
            pthread_mutex_unlock(&q->mutex);

            rr_cpu = (rr_cpu + 1) % num_cpus;
        }
        usleep((unsigned int)next_arrival);
    }

    fclose(f);
    pthread_exit(NULL);
}

/* ── CPU Thread ── */
void *cpu_thread(void *arg) {
    int id = *(int *)arg;
    free(arg);
    struct cpu_queue *q = &queues[id];

    while (is_running) {
        pthread_mutex_lock(&q->mutex);
        
        // Sleep until work arrives or we are shutting down
        while (q->size == 0) {
            pthread_cond_wait(&q->has_work, &q->mutex);
            if (!is_running) {
                pthread_mutex_unlock(&q->mutex);
                goto done;
            }
        }

        struct element task;
        q_pop(q, &task);
        pthread_mutex_unlock(&q->mutex);

        // Emulate task execution
        usleep((unsigned int)task.execution_time);
    }

done:
    pthread_exit(NULL);
}

/* ── Migration / Load Balancer Thread ── */
void *migration_thread(void *arg) {
    while (is_running) {
        usleep(500); // Poll every 0.5 ms

        for (int victim = 0; victim < num_cpus && is_running; victim++) {
            // Find an empty queue
            pthread_mutex_lock(&queues[victim].mutex);
            int is_empty = (queues[victim].size == 0);
            pthread_mutex_unlock(&queues[victim].mutex);
            
            if (!is_empty) continue;

            // Find the busiest queue
            int busiest = -1, busiest_size = 0;
            for (int i = 0; i < num_cpus; i++) {
                if (i == victim) continue;
                pthread_mutex_lock(&queues[i].mutex);
                if (queues[i].size > busiest_size) {
                    busiest_size = queues[i].size;
                    busiest = i;
                }
                pthread_mutex_unlock(&queues[i].mutex);
            }

            if (busiest < 0 || busiest_size <= 1) continue;

            // Calculate tasks to move
            int to_move = busiest_size / 2;

            // Lock both to prevent race conditions (locking in address order prevents deadlocks)
            struct cpu_queue *qa = &queues[busiest < victim ? busiest : victim];
            struct cpu_queue *qb = &queues[busiest < victim ? victim : busiest];
            
            pthread_mutex_lock(&qa->mutex);
            pthread_mutex_lock(&qb->mutex);

            struct cpu_queue *src = &queues[busiest];
            struct cpu_queue *dst = &queues[victim];

            // Migrate tasks
            int moved = 0;
            while (moved < to_move && src->size > 0 && dst->size < dst->capacity) {
                struct element e;
                q_pop(src, &e);
                q_push(dst, e.execution_time);
                moved++;
            }

            // Wake up the idle victim CPU
            if (moved > 0) {
                pthread_cond_signal(&dst->has_work);
            }

            pthread_mutex_unlock(&qb->mutex);
            pthread_mutex_unlock(&qa->mutex);
        }
    }
    pthread_exit(NULL);
}

/* ── Main ── */
int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: ./task3 <trace_file> <cpu_count> <max_queue_size>\n");
        exit(1);
    }

    strncpy(input_file, argv[1], sizeof(input_file) - 1);
    num_cpus = atoi(argv[2]);
    max_queue_size = atoi(argv[3]);

    // Initialize queues and locks
    queues = calloc(num_cpus, sizeof(struct cpu_queue));
    for (int i = 0; i < num_cpus; i++) {
        queues[i].buf = calloc(max_queue_size, sizeof(struct element));
        queues[i].capacity = max_queue_size;
        pthread_mutex_init(&queues[i].mutex, NULL);
        pthread_cond_init(&queues[i].has_work, NULL);
    }

    // Start Producer and Migration
    pthread_t producer_tid, migration_tid;
    pthread_create(&producer_tid, NULL, producer, NULL);
    pthread_create(&migration_tid, NULL, migration_thread, NULL);

    // Start CPUs
    pthread_t *cpu_tids = malloc(num_cpus * sizeof(pthread_t));
    for (int i = 0; i < num_cpus; i++) {
        int *id = malloc(sizeof(int));
        *id = i;
        pthread_create(&cpu_tids[i], NULL, cpu_thread, id);
    }

    // Wait for the trace file to be fully read and distributed
    pthread_join(producer_tid, NULL);

    // Wait for all queues to drain completely
    while (1) {
        int all_empty = 1;
        for (int i = 0; i < num_cpus; i++) {
            pthread_mutex_lock(&queues[i].mutex);
            if (queues[i].size > 0) all_empty = 0;
            pthread_mutex_unlock(&queues[i].mutex);
        }
        if (all_empty) break;
        usleep(100);
    }

    // Signal all threads to shut down
    is_running = 0;
    for (int i = 0; i < num_cpus; i++) {
        pthread_cond_broadcast(&queues[i].has_work);
    }

    // Reap threads
    pthread_join(migration_tid, NULL);
    for (int i = 0; i < num_cpus; i++) {
        pthread_join(cpu_tids[i], NULL);
    }

    // Clean up memory and locks
    for (int i = 0; i < num_cpus; i++) {
        pthread_mutex_destroy(&queues[i].mutex);
        pthread_cond_destroy(&queues[i].has_work);
        free(queues[i].buf);
    }
    free(queues);
    free(cpu_tids);

    return 0;
}