]633;E;sed -n '1,/Don.t change the code below/p' $H/reader-writer-nostarve.c;c55d47d1-b4c2-40f9-bb43-584a47c147ef]633;C#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "common_threads.h"

//
// Your code goes in the structure and functions below
//

typedef struct __rwlock_t {
    sem_t turnstile;   // readers pass through it; a waiting writer holds it
    sem_t lock;        // binary semaphore: protects "readers"
    sem_t writelock;   // allows ONE writer or MANY readers
    int   readers;     // number of readers inside
} rwlock_t;

void rwlock_init(rwlock_t *rw) {
    rw->readers = 0;
    Sem_init(&rw->turnstile, 1);
    Sem_init(&rw->lock, 1);
    Sem_init(&rw->writelock, 1);
}

void rwlock_acquire_readlock(rwlock_t *rw) {
    Sem_wait(&rw->turnstile);       // blocked here while a writer is waiting
    Sem_post(&rw->turnstile);
    Sem_wait(&rw->lock);
    rw->readers++;
    if (rw->readers == 1)           // first reader gets writelock
        Sem_wait(&rw->writelock);
    Sem_post(&rw->lock);
}

void rwlock_release_readlock(rwlock_t *rw) {
    Sem_wait(&rw->lock);
    rw->readers--;
    if (rw->readers == 0)           // last reader lets it go
        Sem_post(&rw->writelock);
    Sem_post(&rw->lock);
}

void rwlock_acquire_writelock(rwlock_t *rw) {
    Sem_wait(&rw->turnstile);       // stop new readers from coming in
    Sem_wait(&rw->writelock);       // wait for the readers inside to leave
}

void rwlock_release_writelock(rwlock_t *rw) {
    Sem_post(&rw->turnstile);
    Sem_post(&rw->writelock);
}

//
// Don't change the code below (just use it!)
// Don't change the code below (just use it!)
// 

int loops;
int value = 0;
int next_id = 0;

rwlock_t lock;

void *reader(void *arg) {
    int i;
    int id = __sync_fetch_and_add(&next_id, 1);
    usleep(id * 25000);               // stagger the readers by 25 ms
    for (i = 0; i < loops; i++) {
        rwlock_acquire_readlock(&lock);
        printf("read %d\n", value);
        usleep(100000);               // hold the read lock for 100 ms
        rwlock_release_readlock(&lock);
    }
    return NULL;
}

void *writer(void *arg) {
    int i;
    usleep(50000);                    // arrive after the readers are in
    for (i = 0; i < loops; i++) {
        rwlock_acquire_writelock(&lock);
        value++;
        printf("write %d\n", value);
        rwlock_release_writelock(&lock);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    assert(argc == 4);
    int num_readers = atoi(argv[1]);
    int num_writers = atoi(argv[2]);
    loops = atoi(argv[3]);

    pthread_t pr[num_readers], pw[num_writers];

    rwlock_init(&lock);

    printf("begin\n");

    int i;
    for (i = 0; i < num_readers; i++)
	Pthread_create(&pr[i], NULL, reader, NULL);
    for (i = 0; i < num_writers; i++)
	Pthread_create(&pw[i], NULL, writer, NULL);

    for (i = 0; i < num_readers; i++)
	Pthread_join(pr[i], NULL);
    for (i = 0; i < num_writers; i++)
	Pthread_join(pw[i], NULL);

    printf("end: value %d\n", value);

    return 0;
}

