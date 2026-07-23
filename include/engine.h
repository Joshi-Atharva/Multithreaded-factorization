#ifndef ENGINE_H
#define ENGINE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <math.h>

typedef struct {
    uint64_t start;
    uint64_t end;
} chunk_t;

typedef struct {
    // Inputs / Configuration
    uint64_t n;
    int num_workers;
    int qcap;
    uint64_t chunk;
    uint64_t limit;

    // Queue State
    chunk_t *queue;
    int qsize;
    int qhead;
    int qtail;

    // Execution state and outputs
    bool found;
    uint64_t factor;
    uint64_t chunk_counter;
    uint64_t total_chunks;
    bool producer_done;

    // Synchronization primitives
    pthread_mutex_t qlock;
    pthread_mutex_t chunk_counter_lock;
    pthread_cond_t qnot_empty;
    pthread_cond_t qnot_full;
    pthread_cond_t finished_cond;

    // Thread handles
    pthread_t *workers;
    pthread_t producer;
} engine_t;

// API Functions
int engine_init(engine_t *eng, uint64_t n, int num_workers, int qcap, uint64_t chunk);
int engine_start(engine_t *eng);
int engine_wait(engine_t *eng, uint64_t *out_factor);
void engine_destroy(engine_t *eng);

bool isPrime(uint64_t num);

#endif // ENGINE_H
