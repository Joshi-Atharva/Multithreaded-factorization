#include "engine.h"
#include <time.h>
#include <string.h>

int main(int argc, char *argv[]) {
    if (argc < 9) {
        printf("Usage: %s -n <num> -w <workers> -q <queue cap> -c <chunk size>\n", argv[0]);
        return 1;
    }

    uint64_t n = 0;
    int workers = 0, qcap = 0;
    uint64_t chunk = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-n")) n = strtoull(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "-w")) workers = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-q")) qcap = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-c")) chunk = strtoull(argv[++i], NULL, 10);
    }

    engine_t eng;
    if (engine_init(&eng, n, workers, qcap, chunk) != 0) {
        fprintf(stderr, "Failed to initialize engine.\n");
        return 1;
    }

    struct timespec begin, finish;
    clock_gettime(CLOCK_MONOTONIC, &begin);

    for (int i = 0; i < workers; i++) {
        printf("Starting thread %d\n", i);
    }

    if (engine_start(&eng) != 0) {
        fprintf(stderr, "Failed to start engine.\n");
        engine_destroy(&eng);
        return 1;
    }

    uint64_t factor = 0;
    engine_wait(&eng, &factor);

    clock_gettime(CLOCK_MONOTONIC, &finish);
    double time_spent = (finish.tv_sec - begin.tv_sec);
    time_spent += (finish.tv_nsec - begin.tv_nsec) / 1000000000.0;

    printf("Time taken: %f seconds\n", time_spent);

    if (factor != 0) {
        printf("Found factor: p=%lu, q=%lu\n", factor, n / factor);
    } else {
        printf("No factor found in range.\n");
    }

    FILE *fp = fopen("output.txt", "a");
    if (fp != NULL) {
        if (factor != 0) {
            fprintf(fp, "Found factor: p=%lu, q=%lu\n", factor, n / factor);
            if (isPrime(factor) && isPrime(n / factor)) {
                fprintf(fp, "Both factors are prime.\n");
            } else {
                fprintf(fp, "not both factors are prime.\n");
            }
        } else {
            fprintf(fp, "No factor found in range.\n");
        }
        fprintf(fp, "Tried Candidates: %d...%lu\n", 2, eng.limit);
        fprintf(fp, "chunks processed: %lu\n", eng.chunk_counter);
        fprintf(fp, "Time taken: %f seconds\n", time_spent);
        fclose(fp);
    }

    engine_destroy(&eng);
    return 0;
}
