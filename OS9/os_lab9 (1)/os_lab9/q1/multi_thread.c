#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define NUM_THREADS 5

sem_t sem;  

void* fun(void* arg) {
    int id = *(int*)arg;

    printf("Thread %d is waiting to access resource...\n", id);
    sem_wait(&sem);   

    // critical section
    printf("Thread %d entered critical section\n", id);
    sleep(3);         
    printf("Thread %d leaving critical section\n", id);

    sem_post(&sem);  
    return NULL;
}

int main() {
    pthread_t threads[NUM_THREADS];
    int ids[NUM_THREADS];

    
    sem_init(&sem, 0, 2);

    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, fun, &ids[i]);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    sem_destroy(&sem);
    return 0;
}

