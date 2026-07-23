#include "engine.h"
#include <assert.h>
#include <stdio.h>

void test_small_composite(void) {
    printf("[TEST] Running test_small_composite (n = 10403)...\n");
    engine_t eng;
    uint64_t n = 10403; // 101 * 103
    uint64_t factor = 0;

    assert(engine_init(&eng, n, 4, 10, 100) == 0);
    assert(engine_start(&eng) == 0);
    assert(engine_wait(&eng, &factor) == 0);
    assert(factor == 101 || factor == 103);
    assert(isPrime(factor) == true);
    engine_destroy(&eng);

    printf("[PASS] test_small_composite passed!\n");
}

void test_prime_number(void) {
    printf("[TEST] Running test_prime_number (n = 100003)...\n");
    engine_t eng;
    uint64_t n = 100003; // Prime number
    uint64_t factor = 0;

    assert(engine_init(&eng, n, 2, 5, 50) == 0);
    assert(engine_start(&eng) == 0);
    assert(engine_wait(&eng, &factor) == 0);
    assert(factor == 0); // No factor found
    engine_destroy(&eng);

    printf("[PASS] test_prime_number passed!\n");
}

void test_large_composite(void) {
    printf("[TEST] Running test_large_composite (n = 1000036000099)...\n");
    engine_t eng;
    uint64_t n = 1000036000099ULL; // 1000003 * 1000033
    uint64_t factor = 0;

    assert(engine_init(&eng, n, 4, 20, 5000) == 0);
    assert(engine_start(&eng) == 0);
    assert(engine_wait(&eng, &factor) == 0);
    assert(factor == 1000003ULL || factor == 1000033ULL);
    engine_destroy(&eng);

    printf("[PASS] test_large_composite passed!\n");
}

int main(void) {
    printf("========== Running Engine Unit Tests ==========\n");
    test_small_composite();
    test_prime_number();
    test_large_composite();
    printf("========== All Unit Tests Passed! ==========\n");
    return 0;
}
