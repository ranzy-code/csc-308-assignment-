/*
 * Practical Session 1: Mutex Lock Demonstration
 * Objective: Demonstrate mutual exclusion using pthread mutex locks
 * Compile:   gcc -o practical1_mutex practical1_mutex.c -lpthread
 * Run:       ./practical1_mutex
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS   10
#define INCREMENTS    100000

/* ── Shared state ── */
long counter_unsafe = 0;   /* No protection  */
long counter_safe   = 0;   /* Mutex-protected */

/* Step 1: Declare and initialise a pthread_mutex_t variable */
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

/* ──────────────────────────────────────────────
 * Thread function WITHOUT mutex (race condition)
 * ────────────────────────────────────────────── */
void *increment_unsafe(void *arg)
{
    for (int i = 0; i < INCREMENTS; i++) {
        /* No lock — read-modify-write is NOT atomic */
        counter_unsafe++;
    }
    return NULL;
}

/* ──────────────────────────────────────────────
 * Thread function WITH mutex (safe)
 * ────────────────────────────────────────────── */
void *increment_safe(void *arg)
{
    for (int i = 0; i < INCREMENTS; i++) {
        /* Step 3: Protect the counter with lock/unlock */
        pthread_mutex_lock(&mutex);
        counter_safe++;                 /* critical section */
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

int main(void)
{
    pthread_t threads[NUM_THREADS];
    long expected = (long)NUM_THREADS * INCREMENTS;

    printf("=== Practical 1: Mutex Lock Demonstration ===\n");
    printf("Threads: %d | Increments per thread: %d\n", NUM_THREADS, INCREMENTS);
    printf("Expected final counter value: %ld\n\n", expected);

    /* ── Step 4a: Run WITHOUT mutex ── */
    counter_unsafe = 0;
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_unsafe, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("WITHOUT mutex → counter = %ld  (expected %ld)\n",
           counter_unsafe, expected);
    printf("  Lost updates : %ld\n\n", expected - counter_unsafe);

    /* ── Step 4b: Run WITH mutex ── */
    counter_safe = 0;
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_safe, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("WITH mutex    → counter = %ld  (expected %ld)\n",
           counter_safe, expected);
    printf("  Lost updates : %ld\n\n", expected - counter_safe);

    /* Step 5: Observation summary */
    printf("=== Observation ===\n");
    if (counter_safe == expected)
        printf("[PASS] Mutex correctly protects the counter.\n");
    if (counter_unsafe != expected)
        printf("[INFO] Without mutex the result is non-deterministic (race condition).\n");

    /* Destroy the mutex when done */
    pthread_mutex_destroy(&mutex);
    return 0;
}