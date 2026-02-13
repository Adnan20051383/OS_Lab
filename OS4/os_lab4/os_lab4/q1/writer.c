#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#define SHM_KEY 0x1234
#define NUM_COUNT 10

int main() {
    int segment_id;
    int *shared_memory;

    // Create shared memory segment
    segment_id = shmget(SHM_KEY, NUM_COUNT * sizeof(int), IPC_CREAT | S_IRUSR | S_IWUSR);
    if (segment_id < 0) {
        perror("shmget");
        return 1;
    }

    // Attach shared memory
    shared_memory = (int *) shmat(segment_id, NULL, 0);
    if (shared_memory == (void *) -1) {
        perror("shmat");
        return 1;
    }

    srand(time(NULL));
    printf("Writer: generating %d random numbers...\n", NUM_COUNT);

    // Write random numbers
    for (int i = 0; i < NUM_COUNT; i++) {
        shared_memory[i] = rand() % 100;  // random number 0–99
        printf("Writer: wrote %d\n", shared_memory[i]);
    }

    printf("Writer: done writing. Shared memory key = 0x%x\n", SHM_KEY);

    // Detach
    shmdt(shared_memory);

    return 0;
}
