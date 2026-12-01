#include <mpi.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    const long long n = 10000000;
    // Each rank owns a consecutive range. The upper bound is exclusive.
    long long first = n * rank / size + 1;
    long long end = n * (rank + 1) / size + 1;
    long long local_sum = 0;
    long long total = 0;

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();

    for (long long number = first; number < end; ++number) {
        local_sum += number;
    }
    MPI_Reduce(&local_sum, &total, 1, MPI_LONG_LONG_INT, MPI_SUM, 0,
               MPI_COMM_WORLD);

    double elapsed = MPI_Wtime() - start;
    double slowest;
    MPI_Reduce(&elapsed, &slowest, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    if (rank == 0) {
        printf("sum=%lld expected=%lld time_seconds=%.9f\n",
               total, n * (n + 1) / 2, slowest);
    }

    MPI_Finalize();
    return 0;
}
