#include <mpi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { HIT_TAG = 42 };

// SplitMix64 with a fixed seed makes the experiment reproducible.
static double random_coordinate(uint64_t *state)
{
    *state += UINT64_C(0x9e3779b97f4a7c15);
    uint64_t value = *state;
    value = (value ^ (value >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    value = (value ^ (value >> 27)) * UINT64_C(0x94d049bb133111eb);
    value ^= value >> 31;
    return (double)(value >> 11) * 0x1.0p-53;
}

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    const long long trials = 10000000;
    long long first = trials * rank / size;
    long long end = trials * (rank + 1) / size;
    // Skip two random draws for every trial before this rank's first trial.
    uint64_t state = UINT64_C(2021)
        + UINT64_C(0x9e3779b97f4a7c15) * (2 * (uint64_t)first);
    long long local_hits = 0;

#ifdef BUFFERED_SEND
    void *send_buffer = NULL;
    int buffer_bytes = 0;
    if (rank != 0) {
        MPI_Pack_size(1, MPI_LONG_LONG_INT, MPI_COMM_WORLD, &buffer_bytes);
        buffer_bytes += MPI_BSEND_OVERHEAD;
        send_buffer = malloc(buffer_bytes);
        if (send_buffer == NULL) {
            fprintf(stderr, "Rank %d could not allocate a send buffer\n", rank);
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }
        MPI_Buffer_attach(send_buffer, buffer_bytes);
    }
#endif

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();

    for (long long trial = first; trial < end; ++trial) {
        double x = random_coordinate(&state);
        double y = random_coordinate(&state);
        if (x * x + y * y <= 1.0) {
            ++local_hits;
        }
    }

    long long total_hits = local_hits;
    if (rank == 0) {
        for (int worker = 1; worker < size; ++worker) {
            long long worker_hits;
#ifdef ANY_SOURCE
            int source = MPI_ANY_SOURCE;
#else
            int source = worker;
#endif
            MPI_Recv(&worker_hits, 1, MPI_LONG_LONG_INT, source, HIT_TAG,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            total_hits += worker_hits;
        }
    } else {
#ifdef BUFFERED_SEND
        MPI_Bsend(&local_hits, 1, MPI_LONG_LONG_INT, 0, HIT_TAG, MPI_COMM_WORLD);
        MPI_Buffer_detach(&send_buffer, &buffer_bytes);
        free(send_buffer);
#else
        MPI_Send(&local_hits, 1, MPI_LONG_LONG_INT, 0, HIT_TAG, MPI_COMM_WORLD);
#endif
    }

    double elapsed = MPI_Wtime() - start;
    double slowest;
    MPI_Reduce(&elapsed, &slowest, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    if (rank == 0) {
        printf("trials=%lld hits=%lld pi=%.9f time_seconds=%.9f\n",
               trials, total_hits, 4.0 * total_hits / trials, slowest);
    }

    MPI_Finalize();
    return 0;
}
