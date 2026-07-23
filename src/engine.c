#include "engine.h"
#include <string.h>

static void set_found(engine_t *eng, uint64_t f)
{
    pthread_mutex_lock(&eng->qlock);
    if (!eng->found)
    {
        eng->found = true;
        eng->factor = f;
    }
    pthread_cond_broadcast(&eng->qnot_full);
    pthread_cond_broadcast(&eng->qnot_empty);
    pthread_mutex_unlock(&eng->qlock);
}

static void enqueue(engine_t *eng, chunk_t c)
{
    pthread_mutex_lock(&eng->qlock);
    while (eng->qsize == eng->qcap && !eng->found)
    {
        pthread_cond_wait(&eng->qnot_full, &eng->qlock);
    }

    if (eng->found)
    {
        pthread_mutex_unlock(&eng->qlock);
        return;
    }

    eng->queue[eng->qtail] = c;
    eng->qtail = (eng->qtail + 1) % eng->qcap;
    eng->qsize++;

    pthread_cond_signal(&eng->qnot_empty);
    pthread_mutex_unlock(&eng->qlock);
}

static bool dequeue(engine_t *eng, chunk_t *out)
{
    pthread_mutex_lock(&eng->qlock);
    while (eng->qsize == 0 && !eng->found && !eng->producer_done)
    {
        pthread_cond_wait(&eng->qnot_empty, &eng->qlock);
    }

    if (eng->found || (eng->qsize == 0 && eng->producer_done))
    {
        pthread_mutex_unlock(&eng->qlock);
        return false;
    }

    *out = eng->queue[eng->qhead];
    eng->qhead = (eng->qhead + 1) % eng->qcap;
    eng->qsize--;

    pthread_cond_signal(&eng->qnot_full);
    pthread_mutex_unlock(&eng->qlock);
    return true;
}

static void *producer_routine(void *arg)
{
    engine_t *eng = (engine_t *)arg;
    uint64_t start = 2, end;

    while (start <= eng->limit && !eng->found)
    {
        end = start + eng->chunk - 1;
        if (end > eng->limit)
            end = eng->limit;

        enqueue(eng, (chunk_t){start, end});

        pthread_mutex_lock(&eng->chunk_counter_lock);
        eng->total_chunks++;
        pthread_mutex_unlock(&eng->chunk_counter_lock);

        start = end + 1;
    }

    pthread_mutex_lock(&eng->qlock);
    eng->producer_done = true;
    pthread_cond_broadcast(&eng->qnot_empty);
    pthread_mutex_unlock(&eng->qlock);

    return NULL;
}

static void *worker_routine(void *arg)
{
    engine_t *eng = (engine_t *)arg;

    while (!eng->found)
    {
        chunk_t c;
        if (!dequeue(eng, &c))
            break;

        for (uint64_t x = c.start; x <= c.end && !eng->found; x++)
        {
            if (eng->n % x == 0)
            {
                set_found(eng, x);
                pthread_mutex_lock(&eng->chunk_counter_lock);
                eng->chunk_counter++;
                pthread_cond_signal(&eng->finished_cond);
                pthread_mutex_unlock(&eng->chunk_counter_lock);
                return NULL;
            }
        }

        pthread_mutex_lock(&eng->chunk_counter_lock);
        eng->chunk_counter++;
        if (eng->producer_done && eng->chunk_counter == eng->total_chunks)
        {
            pthread_cond_signal(&eng->finished_cond);
        }
        pthread_mutex_unlock(&eng->chunk_counter_lock);
    }
    return NULL;
}

int engine_init(engine_t *eng, uint64_t n, int num_workers, int qcap, uint64_t chunk)
{
    if (!eng || num_workers <= 0 || qcap <= 0 || chunk <= 0)
        return -1;

    memset(eng, 0, sizeof(engine_t)); // set all fields to respective zero-values
    eng->n = n;
    eng->num_workers = num_workers;
    eng->qcap = qcap;
    eng->chunk = chunk;
    eng->limit = (uint64_t)floor(sqrt((double)n));

    eng->queue = malloc(sizeof(chunk_t) * qcap);
    if (!eng->queue)
        return -1;

    eng->workers = malloc(sizeof(pthread_t) * num_workers);
    if (!eng->workers)
    {
        free(eng->queue);
        return -1;
    }

    pthread_mutex_init(&eng->qlock, NULL);
    pthread_mutex_init(&eng->chunk_counter_lock, NULL);
    pthread_cond_init(&eng->qnot_empty, NULL);
    pthread_cond_init(&eng->qnot_full, NULL);
    pthread_cond_init(&eng->finished_cond, NULL);

    return 0;
}

int engine_start(engine_t *eng)
{
    if (!eng)
        return -1;

    if (pthread_create(&eng->producer, NULL, producer_routine, eng) != 0)
    {
        return -1;
    }

    for (int i = 0; i < eng->num_workers; i++)
    {
        if (pthread_create(&eng->workers[i], NULL, worker_routine, eng) != 0)
        {
            return -1;
        }
    }

    return 0;
}

int engine_wait(engine_t *eng, uint64_t *out_factor)
{
    if (!eng)
        return -1;

    pthread_mutex_lock(&eng->chunk_counter_lock);
    while (!eng->found && (!eng->producer_done || eng->chunk_counter < eng->total_chunks))
    {
        pthread_cond_wait(&eng->finished_cond, &eng->chunk_counter_lock);
    }
    pthread_mutex_unlock(&eng->chunk_counter_lock);

    pthread_mutex_lock(&eng->qlock);
    pthread_cond_broadcast(&eng->qnot_empty);
    pthread_cond_broadcast(&eng->qnot_full);
    pthread_mutex_unlock(&eng->qlock);

    pthread_join(eng->producer, NULL);
    for (int i = 0; i < eng->num_workers; i++)
    {
        pthread_join(eng->workers[i], NULL);
    }

    if (out_factor)
    {
        *out_factor = eng->factor;
    }
    return 0;
}

void engine_destroy(engine_t *eng)
{
    if (!eng)
        return;

    free(eng->queue);
    free(eng->workers);
    pthread_mutex_destroy(&eng->qlock);
    pthread_mutex_destroy(&eng->chunk_counter_lock);
    pthread_cond_destroy(&eng->qnot_empty);
    pthread_cond_destroy(&eng->qnot_full);
    pthread_cond_destroy(&eng->finished_cond);
}

bool isPrime(uint64_t num)
{
    if (num < 2)
        return false;
    for (uint64_t i = 2; i <= (uint64_t)sqrt((double)num); i++)
    {
        if (num % i == 0)
            return false;
    }
    return true;
}
