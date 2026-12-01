#include <cstdio>
#include <cstdlib>
#include <mpi.h>

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 4) {
        if (rank == 0) {
            std::fprintf(stderr, "Run with at least four MPI processes.\n");
        }
        MPI_Finalize();
        return 1;
    }

    // Keep the original starter program's source and destination arrays.
    int x[10], y[10];
    if (rank == 1) {
        for (int r = 0; r < 10; ++r) {
            x[r] = 10 * r;
        }
#ifdef BUFFERED_SEND
        int buffer_bytes;
        MPI_Pack_size(10, MPI_INT, MPI_COMM_WORLD, &buffer_bytes);
        buffer_bytes += MPI_BSEND_OVERHEAD;
        void *send_buffer = std::malloc(buffer_bytes);
        if (send_buffer == nullptr) {
            std::fprintf(stderr, "Rank 1 could not allocate a send buffer\n");
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }
        MPI_Buffer_attach(send_buffer, buffer_bytes);
        MPI_Bsend(x, 10, MPI_INT, 3, 0, MPI_COMM_WORLD);
        MPI_Buffer_detach(&send_buffer, &buffer_bytes);
        std::free(send_buffer);
#else
        MPI_Ssend(x, 10, MPI_INT, 3, 0, MPI_COMM_WORLD);
#endif
    } else if (rank == 3) {
        MPI_Recv(y, 10, MPI_INT, 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        std::printf("Rank 3 received y =");
        for (int r = 0; r < 10; ++r) {
            std::printf(" %d", y[r]);
        }
        std::puts("");
    }

    MPI_Finalize();
    return 0;
}
