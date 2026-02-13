#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

int shared = 1;
sem_t s;

void *func1(void *arg) {
    sem_wait(&s);   

    // Start Critical Section
    shared = shared + 1;
    // End Critical Section
    printf("Thread 1 increased shared to: %d\n", shared);
    
    sem_post(&s);   
    return NULL;
}

void *func2(void *arg) {
    sem_wait(&s);  

    // Start Critical Section
    shared = shared - 1;
    // End Critical Section
    printf("Thread 2 decreased shared to: %d\n", shared);

    sem_post(&s); 
    return NULL;
}

int main() {
    sem_init(&s, 0, 1);  

    pthread_t thread1, thread2;

    pthread_create(&thread1, NULL, func1, NULL);
    pthread_create(&thread2, NULL, func2, NULL);

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);

    sem_destroy(&s);

    printf("Final value of shared: %d\n", shared);

    return 0;
}
