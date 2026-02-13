#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>

#define NUM_BINS 25
#define NUM_CHILD 4

void printHistogram(int* hist) {
    for (int i = 0; i < NUM_BINS; i++) {
        for (int j = 0; j < hist[i]; j++)
            printf("*");
        printf("\n");
    }
}

void child_process(int start, int end, int fd[]) {
    close(fd[0]); 
    int local_hist[NUM_BINS] = {0};

    for (int i = start; i < end; i++) {
        int r = rand() % NUM_BINS;
        local_hist[r]++;
    }

    write(fd[1], local_hist, sizeof(local_hist));
    close(fd[1]);
    exit(0);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <num_samples>\n", argv[0]);
        return 1;
    }

    int total_samples = atoi(argv[1]);
    int hist[NUM_BINS] = {0};
    int fd[2];
    pipe(fd);

    srand(time(NULL));
    clock_t start = clock();

    int chunk = total_samples / NUM_CHILD;

    for (int i = 0; i < NUM_CHILD; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            int s = i * chunk;
            int e = (i == NUM_CHILD - 1) ? total_samples : s + chunk;
            child_process(s, e, fd);
        }
    }

    close(fd[1]); 
    int temp[NUM_BINS];
    for (int i = 0; i < NUM_CHILD; i++) {
        read(fd[0], temp, sizeof(temp));
        for (int j = 0; j < NUM_BINS; j++)
            hist[j] += temp[j];
    }
    close(fd[0]);

    for (int i = 0; i < NUM_CHILD; i++)
        wait(NULL);

    clock_t end = clock();
    double time_taken = (double)(end - start) / CLOCKS_PER_SEC;

    printf("Parallel execution time for %d samples: %f seconds\n\n",
           total_samples, time_taken);

    printf("Histogram:\n");
    printHistogram(hist);

    return 0;
}

