/*
 * Practical Session 2: Producer-Consumer
 * Objective: Implement the Producer-Consumer problem using POSIX semaphores
 * Compile:   gcc -o practical2_producer_consumer practical2_producer_consumer.c -lpthread
 * Run:       ./practical2_producer_consumer
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>   /* sleep() */

/* ── Configuration ── */
#define BUFFER_SIZE   5     /* fixed-size circular buffer */
#define NUM_ITEMS     15    /* total items to produce/consume */
#define PRODUCER_DELAY 1    /* seconds – slow producer */
#define CONSUMER_DELAY 2    /* seconds – even slower consumer */

/* ── Step 1: Circular buffer ── */
int  buffer[BUFFER_SIZE];
int  in  = 0;   /* next write position */
int  out = 0;   /* next read  position */
int  produced = 0, consumed = 0;   /* stats */

/* ── Step 4: Three semaphores ──
 *   mutex  (1) – binary, protects buffer index updates
 *   empty  (N) – counts free  slots  (initially BUFFER_SIZE)
 *   full   (0) – counts filled slots (initially 0)
 */
sem_t mutex_sem;
sem_t empty_sem;
sem_t full_sem;

/* Utility: print current buffer state */
void print_buffer(const char *who, int item)
{
    printf("[%s] item=%2d | buffer=[", who, item);
    for (int i = 0; i < BUFFER_SIZE; i++) {
        int pos = (out + i) % BUFFER_SIZE;
        if (i < (in - out + BUFFER_SIZE) % BUFFER_SIZE ||
            (in == out && produced > consumed))
            printf("%2d ", buffer[pos]);
        else
            printf(" . ");
    }
    printf("] produced=%d consumed=%d\n", produced, consumed);
}

/* ── Step 2: Producer thread ── */
void *producer(void *arg)
{
    for (int i = 1; i <= NUM_ITEMS; i++) {
        int item = i * 10;          /* generate an item */

        sem_wait(&empty_sem);       /* wait for a free slot  */
        sem_wait(&mutex_sem);       /* enter critical section */

        /* Insert item into circular buffer */
        buffer[in] = item;
        in = (in + 1) % BUFFER_SIZE;
        produced++;
        print_buffer("PRODUCER", item);

        sem_post(&mutex_sem);       /* leave critical section */
        sem_post(&full_sem);        /* signal: one more item  */

        /* Step note: vary this delay to observe different filling speeds */
        sleep(PRODUCER_DELAY);
    }
    return NULL;
}

/* ── Step 3: Consumer thread ── */
void *consumer(void *arg)
{
    for (int i = 0; i < NUM_ITEMS; i++) {
        sem_wait(&full_sem);        /* wait for an available item */
        sem_wait(&mutex_sem);       /* enter critical section     */

        /* Remove item from circular buffer */
        int item = buffer[out];
        out = (out + 1) % BUFFER_SIZE;
        consumed++;
        print_buffer("CONSUMER", item);

        sem_post(&mutex_sem);       /* leave critical section */
        sem_post(&empty_sem);       /* signal: one free slot  */

        sleep(CONSUMER_DELAY);
    }
    return NULL;
}

int main(void)
{
    printf("=== Practical 2: Producer-Consumer Simulation ===\n");
    printf("Buffer size: %d | Items: %d\n\n", BUFFER_SIZE, NUM_ITEMS);

    /* Initialise semaphores */
    sem_init(&mutex_sem, 0, 1);            /* mutex  = 1 */
    sem_init(&empty_sem, 0, BUFFER_SIZE);  /* empty  = N */
    sem_init(&full_sem,  0, 0);            /* full   = 0 */

    pthread_t prod_thread, cons_thread;
    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    printf("\n=== Summary ===\n");
    printf("Total produced : %d\n", produced);
    printf("Total consumed : %d\n", consumed);
    printf("No race conditions, no deadlock, no buffer overflow.\n");

    /* Destroy semaphores */
    sem_destroy(&mutex_sem);
    sem_destroy(&empty_sem);
    sem_destroy(&full_sem);

    return 0;
}