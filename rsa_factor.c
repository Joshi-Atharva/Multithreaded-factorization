#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <math.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <time.h>
#include <string.h>
typedef struct {
    uint64_t start;
    uint64_t end;
} chunk_t;

/*************** Bounded Buffer ***************/
chunk_t *queue;
int qcap, qsize = 0, qhead = 0, qtail = 0;

pthread_mutex_t qlock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t chunk_counter_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t qnot_empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t qnot_full  = PTHREAD_COND_INITIALIZER;
pthread_cond_t finshed_cond = PTHREAD_COND_INITIALIZER;

/*************** Shared State ***************/
volatile bool found = false;     // early stop flag
uint64_t n, factor = 0;
uint64_t chunk_counter = 0;
uint64_t total_chunks = 0;
/*************** Queue Operations ***************/
void enqueue(chunk_t c) {
    pthread_mutex_lock(&qlock);
    while (qsize == qcap && !(bool)atomic_load(&found))
        pthread_cond_wait(&qnot_full, &qlock);

    if ((bool)atomic_load(&found)) { pthread_mutex_unlock(&qlock); return; }

    queue[qtail].start = c.start; queue[qtail].end = c.end;
    qtail = (qtail + 1) % qcap;
    qsize++;
    // printf("Enqueued chunk: [%lu, %lu], queue size: %d\n", c.start, c.end, qsize); // debug print
    pthread_cond_signal(&qnot_empty);
    pthread_mutex_unlock(&qlock);
}

bool dequeue(chunk_t *out) {
    pthread_mutex_lock(&qlock);
    while (qsize == 0 && !(bool)atomic_load(&found))
        pthread_cond_wait(&qnot_empty, &qlock);

    if ((bool)atomic_load(&found) && qsize == 0) {
        pthread_mutex_unlock(&qlock);
        return false;
    }

    out->start = queue[qhead].start; out->end = queue[qhead].end;
    qhead = (qhead + 1) % qcap;
    qsize--;

    pthread_cond_signal(&qnot_full);
    pthread_mutex_unlock(&qlock);
    return true;
}

/*************** Worker Thread ***************/
void *worker(void *arg) {
    // printf("Thread %lu started\n", pthread_self()); // debug print
    while (!(bool)atomic_load(&found)) {
        // printf("Thread %lu waiting for chunk\n", pthread_self()); // debug print
        chunk_t c;
        if (!dequeue(&c)) break; // queue empty & found set

        // printf("Thread %lu processing chunk: [%lu, %lu], found = %d\n", pthread_self(), c.start, c.end, found); // debug print
        
        for (uint64_t x = c.start; x <= c.end && !(bool)atomic_load(&found); x++) {
            // printf("Thread %lu checking %lu\n", pthread_self(), x); // debug print
            if (n % x == 0) {
                factor = x;
                found = true;
                // pthread_cond_broadcast(&qnot_empty);
                // pthread_cond_broadcast(&qnot_full);
                pthread_mutex_lock(&chunk_counter_lock);
                chunk_counter++;
                pthread_cond_signal(&finshed_cond);
                pthread_mutex_unlock(&chunk_counter_lock);
                return NULL;
            }
        }
        pthread_mutex_lock(&chunk_counter_lock);
        chunk_counter++;
        if( chunk_counter == total_chunks ) {
            pthread_cond_signal(&finshed_cond);
        }
        pthread_mutex_unlock(&chunk_counter_lock);

    }
    return NULL;
}

bool isPrime(uint64_t num) {
    if (num < 2) return false;
    for (uint64_t i = 2; i <= sqrt(num); i++) {
        if (num % i == 0) return false;
    }
    return true;
}
/*************** Main ***************/
int main(int argc, char *argv[]) {
    if (argc < 9) {
        printf("Usage: ./rsa -n <num> -w <workers> -q <queue cap> -c <chunk size>\n");
        return 1;
    }

    int workers, chunk;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-n")) n = atoll(argv[++i]);
        else if (!strcmp(argv[i], "-w")) workers = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-q")) qcap = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-c")) chunk = atoi(argv[++i]);
    }

    queue = malloc(sizeof(chunk_t) * qcap);
    pthread_t *t = malloc(sizeof(pthread_t) * workers);

    uint64_t limit = floor(sqrt(n));
    uint64_t start = 2, end;

    // record wall clock time
    struct timespec begin, finish;
    clock_gettime(CLOCK_MONOTONIC, &begin);

    // Create workers
    for (int i = 0; i < workers; i++) {
        printf("Starting thread %d\n", i); // debug print
        pthread_create(&t[i], NULL, worker, NULL);
    }
    // Enqueue chunks
    while (start <= limit && !found) {
        end = start + chunk - 1;
        if (end > limit) end = limit;
        enqueue((chunk_t){start, end});
        total_chunks++;
        start = end + 1;
    }


    pthread_mutex_lock(&chunk_counter_lock);
    while( chunk_counter < total_chunks && !(bool)atomic_load(&found) ) {
        pthread_cond_wait(&finshed_cond, &chunk_counter_lock);
    }
    pthread_mutex_unlock(&chunk_counter_lock);
    // Wake workers to exit when done
    pthread_cond_broadcast(&qnot_empty);
    pthread_cond_broadcast(&qnot_full);

    for (int i = 0; i < workers; i++)
        pthread_join(t[i], NULL);

    free(queue);
    free(t);
    // record wall clock time
    clock_gettime(CLOCK_MONOTONIC, &finish);
    double time_spent = (finish.tv_sec - begin.tv_sec);
    time_spent += (finish.tv_nsec - begin.tv_nsec) / 1000000000.0;

    // write to stdout (log file)
    printf("Time taken: %f seconds\n", time_spent);

    if (factor != 0)
        printf("Found factor: p=%lu, q=%lu\n", factor, n / factor);
    else
        printf("No factor found in range.\n");

    // Write output to file
    FILE *fp = fopen("output.txt", "a");
    if (fp != NULL) {
        if (factor != 0) {
            fprintf(fp, "Found factor: p=%lu, q=%lu\n", factor, n / factor);
            if( isPrime(factor) && isPrime(n / factor) ) {
                fprintf(fp, "Both factors are prime.\n");
            } else {
                fprintf(fp, "not both factors are prime.\n");
            }
        }
        else {
            fprintf(fp, "No factor found in range.\n");
        }
        fprintf(fp, "Tried Candidates: %d...%lu\n", 2, limit); 
        fprintf(fp, "chunks processed: %lu\n", chunk_counter);
        fprintf(fp, "Time taken: %f seconds\n", time_spent);
        fclose(fp);
    }

    return 0;
}
