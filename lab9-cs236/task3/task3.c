/*
 * task3.c — Multi-queue scheduler with per-CPU ready queues
 *
 * Architecture:
 *   - One producer thread reads a trace file and distributes tasks
 *     round-robin across num_cpus ready queues.
 *   - num_cpus CPU threads, each draining its own private ready queue.
 *   - One migration thread watches for empty queues and steals tasks
 *     from the busiest queue to re-balance load.
 *
 * Compile:  gcc -o task3 task3.c -lpthread
 * Run:      ./task3 <trace_file> <cpu_count> <max_queue_size_per_cpu>
 *
 * Trace file format:
 *   <total_batches>
 *   <num_tasks> <exec_time_us> <next_arrival_us>
 *   ...
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdint.h>
#include <limits.h>
#include <sys/types.h>

#define CLOCK_MONOTONIC 1

/* ── element stored in each per-CPU ready queue ── */
struct element {
    int64_t        execution_time;  /* how long the task runs (us)  */
    struct timespec arrival_time;   /* when it was enqueued          */
};

/* ── per-CPU ready queue ── */
struct cpu_queue {
    struct element *buf;            /* circular buffer                */
    int64_t         head;           /* next pop index                 */
    int64_t         tail;           /* next push index                */
    int64_t         size;           /* current occupancy              */
    int64_t         capacity;       /* max elements                   */
    pthread_mutex_t mutex;
    pthread_cond_t  has_work;
};

/* ─────────────────────────────────────────────── globals ─── */
int64_t          num_cpus;
int64_t          max_queue_size;    /* capacity per CPU queue         */
char             input_file[256];
volatile int64_t is_running = 1;   /* set to 0 to stop CPU threads   */

struct cpu_queue *queues;           /* array of per-CPU queues        */

/* ── per-thread metrics ── */
int64_t *num_lock_reqs;
int64_t *total_tasks;
int64_t *avg_lock_wait_time_us;
int64_t *max_task_wait_time_us;
int64_t *min_task_wait_time_us;
int64_t *avg_task_wait_time_us;

/* ── migration metrics ── */
int64_t  migration_invocations = 0;
int64_t *tasks_migrated_out;        /* tasks stolen from each queue   */
int64_t *tasks_migrated_in;         /* tasks received by each queue   */

/* ── global drop counter (producer drops when queue is full) ── */
int64_t reqs_dropped = 0;
pthread_mutex_t drop_mutex = PTHREAD_MUTEX_INITIALIZER;

/* ─────────────────────────────────────────── helpers ─── */

/* Elapsed microseconds between two timespecs */
static inline int64_t elapsed_us(struct timespec *a, struct timespec *b)
{
    return (b->tv_sec - a->tv_sec) * 1000000LL
         + (b->tv_nsec - a->tv_nsec) / 1000LL;
}

/* Push one element onto queue q — caller must hold q->mutex.
 * Returns 1 on success, 0 if full. */
static int q_push(struct cpu_queue *q, int64_t exec_time,
                  struct timespec *arrival)
{
    if (q->size == q->capacity) return 0;
    q->buf[q->tail].execution_time = exec_time;
    q->buf[q->tail].arrival_time   = *arrival;
    q->tail = (q->tail + 1) % q->capacity;
    q->size++;
    return 1;
}

/* Pop one element from queue q — caller must hold q->mutex.
 * Returns 1 on success, 0 if empty. */
static int q_pop(struct cpu_queue *q, struct element *out)
{
    if (q->size == 0) return 0;
    *out   = q->buf[q->head];
    q->head = (q->head + 1) % q->capacity;
    q->size--;
    return 1;
}

/* ─────────────────────────────────────── producer ─── */
void *producer(void *arg)
{
    FILE *f = fopen(input_file, "r");
    if (!f) { perror("Failed to open trace file"); exit(1); }

    int64_t total_batches;
    fscanf(f, "%ld", &total_batches);

    int64_t rr_cpu = 0;   /* round-robin cursor across CPUs */

    while (total_batches--) {
        int64_t num_tasks, exec_time, next_arrival;
        fscanf(f, "%ld %ld %ld", &num_tasks, &exec_time, &next_arrival);

        for (int64_t i = 0; i < num_tasks; i++) {
            /*
             * Distribute task to CPU (rr_cpu) in round-robin order.
             * If that queue is full, drop the task.
             */
            struct cpu_queue *q = &queues[rr_cpu];

            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);

            pthread_mutex_lock(&q->mutex);

            if (!q_push(q, exec_time, &now)) {
                /* Queue full — drop */
                pthread_mutex_unlock(&q->mutex);
                pthread_mutex_lock(&drop_mutex);
                reqs_dropped++;
                pthread_mutex_unlock(&drop_mutex);
            } else {
                pthread_cond_signal(&q->has_work);
                pthread_mutex_unlock(&q->mutex);
            }

            rr_cpu = (rr_cpu + 1) % num_cpus;   /* advance RR cursor */
        }

        usleep((unsigned int)next_arrival);
    }

    fclose(f);
    pthread_exit(NULL);
}

/* ─────────────────────────────────────────── CPU ─── */
void *cpu_thread(void *arg)
{
    int64_t id = *(int64_t *)arg;
    free(arg);

    struct cpu_queue *q = &queues[id];
    struct timespec   ts_lock_start, ts_lock_end, ts_exec_start;

    while (is_running) {
        /* ── measure lock-wait time ── */
        clock_gettime(CLOCK_MONOTONIC, &ts_lock_start);
        pthread_mutex_lock(&q->mutex);
        clock_gettime(CLOCK_MONOTONIC, &ts_lock_end);

        num_lock_reqs[id]++;
        avg_lock_wait_time_us[id] +=
            elapsed_us(&ts_lock_start, &ts_lock_end);

        /* ── wait for work ── */
        while (q->size == 0) {
            pthread_cond_wait(&q->has_work, &q->mutex);
            if (!is_running) {
                pthread_mutex_unlock(&q->mutex);
                goto done;
            }
        }

        /* ── dequeue one task ── */
        struct element task;
        q_pop(q, &task);
        total_tasks[id]++;
        pthread_mutex_unlock(&q->mutex);

        /* ── compute how long the task waited in the queue ── */
        clock_gettime(CLOCK_MONOTONIC, &ts_exec_start);
        int64_t wait = elapsed_us(&task.arrival_time, &ts_exec_start);

        avg_task_wait_time_us[id] += wait;
        if (wait > max_task_wait_time_us[id]) max_task_wait_time_us[id] = wait;
        if (wait < min_task_wait_time_us[id]) min_task_wait_time_us[id] = wait;

        /* ── emulate execution ── */
        usleep((unsigned int)task.execution_time);
    }

done:
    /* Finalise averages */
    if (num_lock_reqs[id] > 0)
        avg_lock_wait_time_us[id] /= num_lock_reqs[id];
    if (total_tasks[id] > 0)
        avg_task_wait_time_us[id] /= total_tasks[id];

    pthread_exit(NULL);
}

/* ──────────────────────────────────── migration thread ─── */
/*
 * Wakes up periodically and checks if any CPU queue is empty.
 * If so, it finds the busiest queue and migrates half its tasks
 * to the empty one.
 */
void *migration_thread(void *arg)
{
    while (is_running) {
        usleep(500);   /* check every 0.5 ms */

        for (int64_t victim = 0; victim < num_cpus && is_running; victim++) {
            /* ── is this queue empty? ── */
            pthread_mutex_lock(&queues[victim].mutex);
            if (queues[victim].size > 0) {
                pthread_mutex_unlock(&queues[victim].mutex);
                continue;
            }
            pthread_mutex_unlock(&queues[victim].mutex);

            /* ── find the busiest queue ── */
            int64_t busiest = -1, busiest_size = 0;

            for (int64_t i = 0; i < num_cpus; i++) {
                if (i == victim) continue;
                pthread_mutex_lock(&queues[i].mutex);
                int64_t sz = queues[i].size;
                pthread_mutex_unlock(&queues[i].mutex);
                if (sz > busiest_size) {
                    busiest_size = sz;
                    busiest      = i;
                }
            }

            if (busiest < 0 || busiest_size <= 1) continue;

            /* ── migrate half of busiest into victim ── */
            int64_t to_move = busiest_size / 2;
            if (to_move == 0) continue;

            /*
             * Lock both queues — use address ordering to avoid deadlock.
             */
            struct cpu_queue *qa = &queues[busiest < victim ? busiest : victim];
            struct cpu_queue *qb = &queues[busiest < victim ? victim : busiest];
            pthread_mutex_lock(&qa->mutex);
            pthread_mutex_lock(&qb->mutex);

            struct cpu_queue *src = &queues[busiest];
            struct cpu_queue *dst = &queues[victim];

            int64_t moved = 0;
            while (moved < to_move && src->size > 0 &&
                   dst->size < dst->capacity) {
                struct element e;
                q_pop(src, &e);
                q_push(dst, e.execution_time, &e.arrival_time);
                moved++;
            }

            if (moved > 0) {
                migration_invocations++;
                tasks_migrated_out[busiest] += moved;
                tasks_migrated_in[victim]   += moved;
                pthread_cond_signal(&dst->has_work);
            }

            pthread_mutex_unlock(&qb->mutex);
            pthread_mutex_unlock(&qa->mutex);
        }
    }
    pthread_exit(NULL);
}

/* ─────────────────────────────────────────────── main ─── */
int main(int argc, char *argv[])
{
    if (argc != 4) {
        fprintf(stderr,
            "Usage: ./task3 <trace_file> <cpu_count> <max_queue_size>\n");
        exit(1);
    }

    strncpy(input_file, argv[1], sizeof(input_file) - 1);
    num_cpus       = atoi(argv[2]);
    max_queue_size = atoi(argv[3]);

    if (num_cpus <= 0 || max_queue_size <= 0) {
        fprintf(stderr, "cpu_count and max_queue_size must be > 0\n");
        exit(1);
    }

    /* ── allocate per-CPU queues ── */
    queues = calloc(num_cpus, sizeof(struct cpu_queue));
    for (int64_t i = 0; i < num_cpus; i++) {
        queues[i].buf      = calloc(max_queue_size, sizeof(struct element));
        queues[i].capacity = max_queue_size;
        queues[i].size = queues[i].head = queues[i].tail = 0;
        pthread_mutex_init(&queues[i].mutex, NULL);
        pthread_cond_init(&queues[i].has_work, NULL);
    }

    /* ── allocate metric arrays ── */
    num_lock_reqs        = calloc(num_cpus, sizeof(int64_t));
    total_tasks          = calloc(num_cpus, sizeof(int64_t));
    avg_lock_wait_time_us = calloc(num_cpus, sizeof(int64_t));
    max_task_wait_time_us = calloc(num_cpus, sizeof(int64_t));
    min_task_wait_time_us = malloc(num_cpus * sizeof(int64_t));
    avg_task_wait_time_us = calloc(num_cpus, sizeof(int64_t));
    tasks_migrated_out   = calloc(num_cpus, sizeof(int64_t));
    tasks_migrated_in    = calloc(num_cpus, sizeof(int64_t));

    for (int64_t i = 0; i < num_cpus; i++)
        min_task_wait_time_us[i] = INT64_MAX;

    /* ── start threads ── */
    struct timespec wall_start, wall_end;
    clock_gettime(CLOCK_MONOTONIC, &wall_start);

    pthread_t producer_tid, migration_tid;
    pthread_create(&producer_tid, NULL, producer, NULL);
    pthread_create(&migration_tid, NULL, migration_thread, NULL);

    pthread_t *cpu_tids = malloc(num_cpus * sizeof(pthread_t));
    for (int64_t i = 0; i < num_cpus; i++) {
        int64_t *id = malloc(sizeof(int64_t));
        *id = i;
        pthread_create(&cpu_tids[i], NULL, cpu_thread, id);
    }

    /* ── wait for producer to finish ── */
    pthread_join(producer_tid, NULL);

    /* ── wait until all queues drain ── */
    while (1) {
        int all_empty = 1;
        for (int64_t i = 0; i < num_cpus; i++) {
            pthread_mutex_lock(&queues[i].mutex);
            if (queues[i].size > 0) all_empty = 0;
            pthread_mutex_unlock(&queues[i].mutex);
        }
        if (all_empty) break;
        usleep(100);
    }

    /* ── signal CPU and migration threads to stop ── */
    is_running = 0;
    for (int64_t i = 0; i < num_cpus; i++)
        pthread_cond_broadcast(&queues[i].has_work);

    pthread_join(migration_tid, NULL);
    for (int64_t i = 0; i < num_cpus; i++)
        pthread_join(cpu_tids[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &wall_end);
    int64_t total_time_us =
        (wall_end.tv_sec  - wall_start.tv_sec)  * 1000000LL +
        (wall_end.tv_nsec - wall_start.tv_nsec) / 1000LL;

    /* ── print metrics ── */
    printf("\n=== Per-CPU statistics ===\n\n");
    double avg_lock_all = 0;
    int64_t grand_tasks = 0;

    for (int64_t i = 0; i < num_cpus; i++) {
        if (total_tasks[i] == 0)
            min_task_wait_time_us[i] = 0;

        avg_lock_all += avg_lock_wait_time_us[i];
        grand_tasks  += total_tasks[i];

        printf("CPU ID                      : %ld\n", i);
        printf("  Lock requests             : %ld\n", num_lock_reqs[i]);
        printf("  Tasks processed           : %ld\n", total_tasks[i]);
        printf("  Avg lock-wait time        : %ld us\n", avg_lock_wait_time_us[i]);
        printf("  Max task queue-wait       : %ld us\n", max_task_wait_time_us[i]);
        printf("  Min task queue-wait       : %ld us\n", min_task_wait_time_us[i]);
        printf("  Avg task queue-wait       : %ld us\n", avg_task_wait_time_us[i]);
        printf("  Tasks migrated OUT        : %ld\n", tasks_migrated_out[i]);
        printf("  Tasks migrated IN         : %ld\n", tasks_migrated_in[i]);
        printf("\n");
    }

    printf("=== Global statistics ===\n\n");
    printf("Total tasks processed         : %ld\n", grand_tasks);
    printf("Requests dropped (queue full) : %ld\n", reqs_dropped);
    printf("Migration thread invocations  : %ld\n", migration_invocations);
    printf("Total wall-clock time         : %ld us\n", total_time_us);
    printf("Avg lock-wait (all CPUs)      : %.2f us\n",
           num_cpus > 0 ? avg_lock_all / num_cpus : 0.0);

    /* ── cleanup ── */
    for (int64_t i = 0; i < num_cpus; i++) {
        pthread_mutex_destroy(&queues[i].mutex);
        pthread_cond_destroy(&queues[i].has_work);
        free(queues[i].buf);
    }
    free(queues);
    free(cpu_tids);
    free(num_lock_reqs);
    free(total_tasks);
    free(avg_lock_wait_time_us);
    free(max_task_wait_time_us);
    free(min_task_wait_time_us);
    free(avg_task_wait_time_us);
    free(tasks_migrated_out);
    free(tasks_migrated_in);
    pthread_mutex_destroy(&drop_mutex);

    return 0;
}