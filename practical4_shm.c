/*
 * Practical Session 4: Shared Memory Programming
 * Objective: Implement inter-process communication using shared memory
 * Compile:   gcc -o practical4_shm practical4_shm.c -lpthread
 * Run:       ./practical4_shm
 *
 * Uses System V shared memory (shmget/shmat/shmdt/shmctl).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>    /* shmget, shmat, shmdt, shmctl */
#include <sys/wait.h>
#include <semaphore.h>  /* POSIX semaphore for synchronisation */
#include <fcntl.h>

/* ── Shared memory layout ── */
#define SHM_SIZE   4096          /* 4 KB shared segment  */
#define SHM_KEY    0x1234        /* arbitrary unique key */
#define SEM_NAME   "/csc308_shm_sem"

/* Data structure we place inside the shared memory segment */
typedef struct {
    int   data[64];     /* shared integer array          */
    int   count;        /* how many items written        */
    char  message[256]; /* a text message from writer    */
    int   writer_done;  /* flag: writer has finished     */
} SharedData;

/* ─────────────────────────────────────────────────────
 * PARENT  = writer  (writes data into shared memory)
 * CHILD   = reader  (reads data out of shared memory)
 * ───────────────────────────────────────────────────── */

int main(void)
{
    printf("=== Practical 4: Shared Memory Programming ===\n\n");

    /* ─── Step 1: Create a shared memory segment ─── */
    int shmid = shmget(SHM_KEY, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid == -1) {
        perror("shmget failed");
        exit(EXIT_FAILURE);
    }
    printf("[PARENT] Shared memory segment created (shmid=%d, size=%d bytes)\n",
           shmid, SHM_SIZE);

    /* ─── Step 4: Named POSIX semaphore for synchronisation ─── */
    /* Remove any stale semaphore from a previous run */
    sem_unlink(SEM_NAME);
    sem_t *sem = sem_open(SEM_NAME, O_CREAT | O_EXCL, 0666, 0);
    if (sem == SEM_FAILED) {
        perror("sem_open failed");
        shmctl(shmid, IPC_RMID, NULL);
        exit(EXIT_FAILURE);
    }
    printf("[PARENT] Semaphore '%s' created.\n\n", SEM_NAME);

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        shmctl(shmid, IPC_RMID, NULL);
        sem_close(sem);
        sem_unlink(SEM_NAME);
        exit(EXIT_FAILURE);
    }

    /* ═══════════════════════════════════════════
     *  CHILD PROCESS – Reader
     * ═══════════════════════════════════════════ */
    if (pid == 0) {
        /* ─── Step 2: Attach shared memory in child ─── */
        SharedData *shd = (SharedData *)shmat(shmid, NULL, 0);
        if (shd == (SharedData *)-1) {
            perror("[CHILD] shmat failed");
            exit(EXIT_FAILURE);
        }
        printf("[CHILD ] Attached to shared memory.\n");

        /* ─── Step 4: Wait until parent signals that data is ready ─── */
        printf("[CHILD ] Waiting for data from parent...\n");
        sem_wait(sem);   /* blocks until parent calls sem_post */

        /* ─── Step 3: Read data written by parent ─── */
        printf("[CHILD ] Data received!\n");
        printf("[CHILD ] Message : \"%s\"\n", shd->message);
        printf("[CHILD ] Count   : %d\n", shd->count);
        printf("[CHILD ] Values  : ");
        for (int i = 0; i < shd->count; i++)
            printf("%d ", shd->data[i]);
        printf("\n");
        printf("[CHILD ] Writer done flag: %d\n\n", shd->writer_done);

        /* ─── Step 5: Detach shared memory ─── */
        if (shmdt(shd) == -1)
            perror("[CHILD] shmdt failed");
        else
            printf("[CHILD ] Detached from shared memory.\n");

        sem_close(sem);
        exit(EXIT_SUCCESS);
    }

    /* ═══════════════════════════════════════════
     *  PARENT PROCESS – Writer
     * ═══════════════════════════════════════════ */

    /* ─── Step 2: Attach shared memory in parent ─── */
    SharedData *shd = (SharedData *)shmat(shmid, NULL, 0);
    if (shd == (SharedData *)-1) {
        perror("[PARENT] shmat failed");
        wait(NULL);
        shmctl(shmid, IPC_RMID, NULL);
        sem_close(sem);
        sem_unlink(SEM_NAME);
        exit(EXIT_FAILURE);
    }
    printf("[PARENT] Attached to shared memory.\n");

    /* ─── Step 3: Write data into shared memory ─── */
    sleep(1);    /* simulate some work before writing */

    memset(shd, 0, sizeof(SharedData));
    shd->count = 10;
    for (int i = 0; i < shd->count; i++)
        shd->data[i] = (i + 1) * 5;   /* 5, 10, 15, ..., 50 */

    snprintf(shd->message, sizeof(shd->message),
             "Hello from parent PID %d!", getpid());
    shd->writer_done = 1;

    printf("[PARENT] Wrote %d values into shared memory.\n", shd->count);
    printf("[PARENT] Message: \"%s\"\n", shd->message);

    /* ─── Step 4: Signal child that data is ready ─── */
    sem_post(sem);
    printf("[PARENT] Signalled child via semaphore.\n\n");

    /* Wait for child to finish */
    wait(NULL);
    printf("[PARENT] Child has finished reading.\n");

    /* ─── Step 5: Cleanup ─── */
    if (shmdt(shd) == -1)
        perror("[PARENT] shmdt failed");
    else
        printf("[PARENT] Detached from shared memory (shmdt).\n");

    /* Remove the shared memory segment from the kernel */
    if (shmctl(shmid, IPC_RMID, NULL) == -1)
        perror("[PARENT] shmctl IPC_RMID failed");
    else
        printf("[PARENT] Shared memory segment removed (shmctl IPC_RMID).\n");

    sem_close(sem);
    sem_unlink(SEM_NAME);
    printf("[PARENT] Semaphore cleaned up.\n");

    printf("\n=== Applications ===\n");
    printf("  Database servers  – shared buffer pools\n");
    printf("  Web servers       – shared cache segments\n");
    printf("  Scientific HPC    – large data exchange between processes\n");
    printf("  Real-time systems – low-latency IPC without copying\n");
    printf("\nShared memory + semaphores = foundation of high-performance IPC in Linux.\n");

    return 0;
}