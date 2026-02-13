#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define MAX_COUNT 10

int count = 0;
int readcount = 0;

sem_t mutex;      // protects readcount
sem_t wrt;        // writer lock
sem_t queue;      // fairness semaphore

void* reader(void* arg) {
    int id = *(int*)arg;

    while (1) {
        sem_wait(&queue);     // wait in line
        sem_wait(&mutex);
        readcount++;
        if (readcount == 1)
            sem_wait(&wrt);
        sem_post(&mutex);
        sem_post(&queue);

        // critical section
        printf("Reader PID=%d reads count=%d\n", id, count);
        sleep(1);

        sem_wait(&mutex);
        readcount--;
        if (readcount == 0)
            sem_post(&wrt);
        sem_post(&mutex);

        if (count >= MAX_COUNT)
            break;
    }
    return NULL;
}

void* writer(void* arg) {
    int id = *(int*)arg;

    while (1) {
        sem_wait(&queue);     // wait in line
        sem_wait(&wrt);

        if (count >= MAX_COUNT) {
            sem_post(&wrt);
            sem_post(&queue);
            break;
        }
	// critical section
        count++;
        printf("Writer PID=%d updates count=%d\n", id, count);
        sleep(1);

        sem_post(&wrt);
        sem_post(&queue);
    }
    return NULL;
}

int main() {
    pthread_t r1, r2, w;
    int id1 = 1, id2 = 2, idw = 100;

    sem_init(&mutex, 0, 1);
    sem_init(&wrt, 0, 1);
    sem_init(&queue, 0, 1);

    pthread_create(&r1, NULL, reader, &id1);
    pthread_create(&r2, NULL, reader, &id2);
    pthread_create(&w, NULL, writer, &idw);

    pthread_join(r1, NULL);
    pthread_join(r2, NULL);
    pthread_join(w, NULL);

    sem_destroy(&mutex);
    sem_destroy(&wrt);
    sem_destroy(&queue);

    return 0;
}

