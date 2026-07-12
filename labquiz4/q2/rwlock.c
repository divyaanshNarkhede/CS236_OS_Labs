#include "rwlock.h"

void InitalizeReadWriteLock(struct read_write_lock * rw)
{
    rw->readers=0;
    rw->writing=0;
    rw->readers_waiting=0;

    pthread_mutex_init(&rw->lock,NULL);

    pthread_cond_init(&rw->reader_wait,NULL);
    pthread_cond_init(&rw->writer_wait,NULL);
}

void ReaderLock(struct read_write_lock * rw)
{
    pthread_mutex_lock(&rw->lock);
    rw->readers_waiting++;
    while(rw->writing) {
        pthread_cond_wait(&rw->reader_wait,&rw->lock);
    }
    rw->readers_waiting--;
    rw->readers++;
    pthread_mutex_unlock(&rw->lock);
}

void ReaderUnlock(struct read_write_lock * rw)
{
    pthread_mutex_lock(&rw->lock);
    rw->readers--;
    if(rw->readers==0) {
        pthread_cond_signal(&rw->writer_wait);
    }
    pthread_mutex_unlock(&rw->lock);
}

void WriterLock(struct read_write_lock * rw)
{
    pthread_mutex_lock(&rw->lock);
    while(rw->readers!=0 || rw->writing) {
        pthread_cond_wait(&rw->writer_wait,&rw->lock);
    }
    rw->writing=1;
    pthread_mutex_unlock(&rw->lock);
}

void WriterUnlock(struct read_write_lock * rw)
{
    pthread_mutex_lock(&rw->lock);
    rw->writing=0;
    if(rw->readers_waiting) {
        pthread_cond_broadcast(&rw->reader_wait);
    }
    else {
        pthread_cond_signal(&rw->writer_wait);
    }
    pthread_mutex_unlock(&rw->lock);

}
