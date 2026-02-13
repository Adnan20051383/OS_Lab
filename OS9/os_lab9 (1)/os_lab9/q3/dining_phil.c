#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define N 5   

sem_t chopsticks[N];


void think(int id) {
    printf("Philosopher %d is THINKING.\n", id);
    sleep(1);
}

void hungry(int id) {
    printf("Philosopher %d wants to EAT.\n", id);
    sleep(1);
}

void pickup(int id, int fork) {
    sem_wait(&forks[fork]);
    printf("Philosopher %d picked up chopstick %d.\n", id, fork);
}

void eat(int id) {
    printf("Philosopher %d is EATING.\n", id);
    sleep(2);
}

void putdown(int id, int fork) {
    sem_post(&forks[fork]);
    printf("Philosopher %d put down chopstick %d.\n", id, fork);
}


void *philosopher(void *arg) {
    int id = *(int *)arg;
    int left  = id;
    int right = (id + 1) % N;

    while (1) {
        think(id);

        hungry(id);

        if (id % 2 == 0) {
            // EVEN philosopher: pick RIGHT first
            pickup(id, right);
            pickup(id, left);
        } else {
            // ODD philosopher: pick LEFT first
            pickup(id, left);
            pickup(id, right);
        }

        eat(id);

        putdown(id, left);
        putdown(id, right);
    }
}


int main() {
    pthread_t threads[N];
    int ids[N];

    for (int i = 0; i < N; i++)
        sem_init(&forks[i], 0, 1);

    for (int i = 0; i < N; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, philosopher, &ids[i]);
    }

    for (int i = 0; i < N; i++)
        pthread_join(threads[i], NULL);

    for (int i = 0; i < N; i++)
        sem_destroy(&chopsticks[i]);

    return 0;
}

