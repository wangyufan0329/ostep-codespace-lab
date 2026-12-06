#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include "common_threads.h"
#include <assert.h>

//
// Here, you have to write (almost) ALL the code. Oh no!
// How can you show that a thread does not starve
// when attempting to acquire this mutex you build?
//

#define NS_MAX 64                   // at most this many threads at the same time

typedef struct __ns_mutex_t {
    sem_t guard;                    // protects "next"
    sem_t slot[NS_MAX];             // slot[t % NS_MAX] == 1: ticket t may enter
    unsigned int next;              // next ticket to hand out
    unsigned int serving;           // ticket of the current holder
} ns_mutex_t;

void ns_mutex_init(ns_mutex_t *m) {
    int i;
    Sem_init(&m->guard, 1);
    for (i = 0; i < NS_MAX; i++)
        Sem_init(&m->slot[i], i == 0 ? 1 : 0);   // ticket 0 may enter at once
    m->next = 0;
    m->serving = 0;
}

void ns_mutex_acquire(ns_mutex_t *m) {
    Sem_wait(&m->guard);
    unsigned int t = m->next++;                  // take a ticket
    Sem_post(&m->guard);
    Sem_wait(&m->slot[t % NS_MAX]);              // wait until my number is called
    m->serving = t;                              // I am the holder now
}

void ns_mutex_release(ns_mutex_t *m) {
    Sem_post(&m->slot[(m->serving + 1) % NS_MAX]);   // call the next number
}

ns_mutex_t m;
int loops;
long counter = 0;                   // protected by m
unsigned int grants = 0;            // how many times m was granted (protected by m)

void *worker(void *arg) {
    int i;
    for (i = 0; i < loops; i++) {
        ns_mutex_acquire(&m);
        assert(m.serving == grants);    // granted in exactly the order of the tickets
        grants++;
        counter++;
        ns_mutex_release(&m);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    assert(argc == 3);
    int num_threads = atoi(argv[1]);
    loops = atoi(argv[2]);
    assert(num_threads > 0 && num_threads <= NS_MAX);

    pthread_t p[num_threads];
    printf("parent: begin\n");
    ns_mutex_init(&m);

    int i;
    for (i = 0; i < num_threads; i++)
        Pthread_create(&p[i], NULL, worker, NULL);
    for (i = 0; i < num_threads; i++)
        Pthread_join(p[i], NULL);

    printf("counter = %ld (expected %ld), grants = %u\n",
           counter, (long) num_threads * loops, grants);
    printf("parent: end\n");
    return 0;
}

