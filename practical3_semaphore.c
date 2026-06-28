/*
 * Practical Session 3: Semaphore Implementation in C
 * Objective: Compare mutex locks and semaphores for protecting shared resources
 * Compile:   gcc -o practical3_semaphore practical3_semaphore.c -lpthread -lrt
 * Run:       ./practical3_semaphore
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

#define NUM_THREADS   12
#define INCREMENTS    500000

/* ── Shared state ── */
long counter_mutex = 0;
long counter_sem   = 0;
long counter_count = 0;   /* counting semaphore demo */

/* ── Synchronisation primitives ── */
pthread_mutex_t  mutex = PTHREAD_MUTEX_INITIALIZER;
sem_t            binary_sem;    /* behaves like a mutex  */
sem_t            count_sem;     /* counting semaphore (3 simultaneous) */

#define MAX_CONCURRENT 3        /* Step 4: allow 3 threads at once */

/* Track concurrency for the counting semaphore demo */
int active_threads = 0;
int peak_active    = 0;
pthread_mutex_t stat_lock = PTHREAD_MUTEX_INITIALIZER;

/* ─────────────────────────────────────────────
 * Step 3: Mutex version
 * ───────────────────────────────────────────── */
void *thread_mutex(void *arg)
{
    for (int i = 0; i < INCREMENTS; i++) {
        pthread_mutex_lock(&mutex);
        counter_mutex++;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

/* ─────────────────────────────────────────────
 * Step 2: Binary semaphore version
 * ───────────────────────────────────────────── */
void *thread_semaphore(void *arg)
{
    for (int i = 0; i < INCREMENTS; i++) {
        sem_wait(&binary_sem);   /* P() – decrement, block if 0 */
        counter_sem++;
        sem_post(&binary_sem);   /* V() – increment              */
    }
    return NULL;
}

/* ─────────────────────────────────────────────
 * Step 4: Counting semaphore version
 *   Up to MAX_CONCURRENT threads may be inside simultaneously.
 * ───────────────────────────────────────────── */
void *thread_counting(void *arg)
{
    sem_wait(&count_sem);   /* enter: allows up to MAX_CONCURRENT */

    /* Track active thread count for observation */
    pthread_mutex_lock(&stat_lock);
    active_threads++;
    if (active_threads > peak_active)
        peak_active = active_threads;
    pthread_mutex_unlock(&stat_lock);

    /* Simulate work inside the protected section */
    for (volatile int i = 0; i < 50000; i++);  /* busy work */

    pthread_mutex_lock(&stat_lock);
    active_threads--;
    counter_count++;
    pthread_mutex_unlock(&stat_lock);

    sem_post(&count_sem);   /* leave */
    return NULL;
}

/* Helper: time a benchmark and return elapsed ms */
static long elapsed_ms(struct timespec *start, struct timespec *end)
{
    return (end->tv_sec  - start->tv_sec)  * 1000
         + (end->tv_nsec - start->tv_nsec) / 1000000;
}

int main(void)
{
    pthread_t threads[NUM_THREADS];
    struct timespec t0, t1;
    long expected = (long)NUM_THREADS * INCREMENTS;

    printf("=== Practical 3: Semaphore Implementation in C ===\n");
    printf("Threads: %d | Increments: %d | Expected: %ld\n\n",
           NUM_THREADS, INCREMENTS, expected);

    /* ── Initialise semaphores ── */
    sem_init(&binary_sem, 0, 1);            /* Step 1 */
    sem_init(&count_sem,  0, MAX_CONCURRENT); /* Step 4 */

    /* ── Benchmark A: pthread_mutex ── */
    counter_mutex = 0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, thread_mutex, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &t1);

    long time_mutex = elapsed_ms(&t0, &t1);
    printf("--- Mutex result ---\n");
    printf("  Counter : %ld  (correct=%s)\n", counter_mutex,
           counter_mutex == expected ? "YES" : "NO");
    printf("  Time    : %ld ms\n\n", time_mutex);

    /* ── Benchmark B: binary semaphore ── */
    counter_sem = 0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, thread_semaphore, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &t1);

    long time_sem = elapsed_ms(&t0, &t1);
    printf("--- Binary semaphore result ---\n");
    printf("  Counter : %ld  (correct=%s)\n", counter_sem,
           counter_sem == expected ? "YES" : "NO");
    printf("  Time    : %ld ms\n\n", time_sem);

    /* ── Step 5: Performance comparison ── */
    printf("--- Performance comparison ---\n");
    printf("  Mutex           : %ld ms\n", time_mutex);
    printf("  Binary semaphore: %ld ms\n", time_sem);
    if (time_mutex < time_sem)
        printf("  Verdict: Mutex is faster (simpler kernel path)\n\n");
    else
        printf("  Verdict: Semaphore comparable or faster here\n\n");

    /* ── Benchmark C: counting semaphore (3 concurrent) ── */
    counter_count = 0;
    active_threads = 0;
    peak_active = 0;
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, thread_counting, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("--- Counting semaphore (max %d concurrent) ---\n", MAX_CONCURRENT);
    printf("  Threads completed : %ld / %d\n", counter_count, NUM_THREADS);
    printf("  Peak concurrency  : %d  (limit = %d)\n", peak_active, MAX_CONCURRENT);
    printf("\n=== Key Takeaway ===\n");
    printf("  Mutexes: simple, fast, binary (0 or 1).\n");
    printf("  Semaphores: flexible, counting (0..N).\n");
    printf("  Use counting semaphores for resource pools\n");
    printf("  (DB connections, printer queues, thread pools).\n");

    /* Discussion question from slide: printed as a reminder */
    printf("\n[Discussion] When would you use a counting semaphore over a mutex?\n");
    printf("  → When multiple identical resources exist and you want to\n");
    printf("    allow concurrent access up to that resource count.\n");

    pthread_mutex_destroy(&mutex);
    pthread_mutex_destroy(&stat_lock);
    sem_destroy(&binary_sem);
    sem_destroy(&count_sem);
    return 0;
}