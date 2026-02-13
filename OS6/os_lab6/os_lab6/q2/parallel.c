#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>

int *a, *b;
int n, mid;
int sum_left = 0;

double get_time()
{
    struct timeval t;
    gettimeofday(&t, NULL);
    return t.tv_sec + t.tv_usec * 1e-6;
}

void *prefix_left(void *arg)
{
    b[0] = a[0];
    for (int i = 1; i < mid; i++)
        b[i] = b[i - 1] + a[i];

    sum_left = b[mid - 1];  
    pthread_exit(NULL);
}

void *prefix_right(void *arg)
{
    b[mid] = a[mid];
    for (int i = mid + 1; i < n; i++)
        b[i] = b[i - 1] + a[i];

    pthread_exit(NULL);
}

void *add_sum_to_right(void *arg)
{
    for (int i = mid; i < n; i++)
        b[i] += sum_left;

    pthread_exit(NULL);
}

int main()
{
    printf("Enter n: ");
    scanf("%d", &n);

    a = malloc(n * sizeof(int));
    b = malloc(n * sizeof(int));


    for (int i = 0; i < n; i++)
        a[i] = rand() % 10 + 1;

    mid = n / 2;

    pthread_t t1, t2, t3;

    double start = get_time();

    pthread_create(&t1, NULL, prefix_left, NULL);
    pthread_create(&t2, NULL, prefix_right, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    pthread_create(&t3, NULL, add_sum_to_right, NULL);
    pthread_join(t3, NULL);

    double end = get_time();

    printf("Two-thread prefix sum time: %f seconds\n", end - start);

    free(a);
    free(b);
    return 0;
}

