#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define MAX_READERS 1000
#define MAX_WRITERS 1000

struct read_write_lock
{
    int readers;
    int writing;
    int readers_waiting;

    pthread_mutex_t lock;

    pthread_cond_t reader_wait;
    pthread_cond_t writer_wait;
};

void InitalizeReadWriteLock(struct read_write_lock * rw);
void ReaderLock(struct read_write_lock * rw);
void ReaderUnlock(struct read_write_lock * rw);
void WriterLock(struct read_write_lock * rw);
void WriterUnlock(struct read_write_lock * rw);
