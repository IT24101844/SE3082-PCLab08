#include <mpi.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank, size, name_length;
    char host[MPI_MAX_PROCESSOR_NAME];
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Get_processor_name(host, &name_length);

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();
    printf("%s from rank %d of %d on %s\n",
           rank == 0 ? "Hello World!" : "Hello", rank, size, host);
    fflush(stdout);

    double elapsed = MPI_Wtime() - start;
    double slowest;
    MPI_Reduce(&elapsed, &slowest, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    if (rank == 0) {
        printf("time_seconds=%.9f\n", slowest);
    }

    MPI_Finalize();
    return 0;
}
