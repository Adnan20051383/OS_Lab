#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

void prefix_serial(int *a, int *b, int n)
{
    b[0] = a[0];
    for (int i = 1; i < n; i++)
        b[i] = b[i - 1] + a[i];
}

double get_time()
{
    struct timeval t;
    gettimeofday(&t, NULL);
    return t.tv_sec + t.tv_usec * 1e-6;
}

int main()
{
    int n;
    printf("Enter n: ");
    scanf("%d", &n);

    int *a = malloc(n * sizeof(int));
    int *b = malloc(n * sizeof(int));

    for (int i = 0; i < n; i++)
        a[i] = rand() % 10 + 1;

    double start = get_time();

    prefix_serial(a, b, n);

    double end = get_time();

    printf("Serial prefix sum time: %f seconds\n", end - start);

    free(a);
    free(b);
    return 0;
}

