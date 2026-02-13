#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NUM_BINS 25

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <num_samples>\n", argv[0]);
        return 1;
    }

    int samples = atoi(argv[1]);
    int hist[NUM_BINS] = {0};

    srand(time(NULL));
    clock_t start = clock();

    for (int i = 0; i < samples; i++) {
        int r = rand() % NUM_BINS;
        hist[r]++;
    }

    clock_t end = clock();
    double time_taken = (double)(end - start) / CLOCKS_PER_SEC;

    printf("Serial execution time for %d samples: %f seconds\n", samples, time_taken);

    return 0;
}

