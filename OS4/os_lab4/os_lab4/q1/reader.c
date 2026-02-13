#include <stdio.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <sys/stat.h>

#define SHM_KEY 0x1234
#define NUM_COUNT 10

int main() {
    int segment_id;
    int *shared_memory;

    // Access the same shared memory segment
    segment_id = shmget(SHM_KEY, NUM_COUNT * sizeof(int), S_IRUSR | S_IWUSR);
    if (segment_id < 0) {
        perror("shmget");
        return 1;
    }

    // Attach
    shared_memory = (int *) shmat(segment_id, NULL, 0);
    if (shared_memory == (void *) -1) {
        perror("shmat");
        return 1;
    }

    int sum = 0;
    printf("Reader: reading numbers...\n");
    for (int i = 0; i < NUM_COUNT; i++) {
        printf("Reader: read %d\n", shared_memory[i]);
        sum += shared_memory[i];
    }

    printf("Reader: sum = %d\n", sum);

    // Detach and remove shared memory
    shmdt(shared_memory);
    shmctl(segment_id, IPC_RMID, NULL);

    return 0;
}

