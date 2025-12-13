// /*
//  * Solves the Panfilov model using an explicit numerical scheme.
//  * Based on code originally provided by Xing Cai, Simula Research Laboratory
//  * and reimplementation by Scott B. Baden, UCSD
//  *
//  * Optimized MPI+OpenMP Implementation
//  * Support for 1D and 2D processor geometries
//  * Ghost cell communication with proper handling of non-uniform decomposition
//  */

// #include <stdio.h>
// #include <assert.h>
// #include <stdlib.h>
// #include <string.h>
// #include <math.h>
// #include <sys/time.h>
// #include <mpi.h>
// #include <omp.h>

// #define NB 1
// #define NC_B 2
// #define kMicro 1.0e-6
// #define MIN(a, b) ((a) < (b) ? (a) : (b))

// typedef struct
// {
//     int rank, nprocs;
//     int px, py;
//     int row_id, col_id;
//     int local_rows, local_cols;
//     int global_rows, global_cols;
//     int row_start, col_start;
// } ProcessInfo;

// double getTime()
// {
//     struct timeval TV;
//     struct timezone TZ;
//     const int RC = gettimeofday(&TV, &TZ);
//     if (RC == -1)
//     {
//         fprintf(stderr, "ERROR: Bad call to gettimeofday\n");
//         return -1;
//     }
//     return (double)TV.tv_sec + kMicro * (double)TV.tv_usec;
// }

// double **alloc2D(int m, int n)
// {
//     double **E = (double **)malloc(sizeof(double *) * m + sizeof(double) * m * n);
//     assert(E);
//     for (int j = 0; j < m; j++)
//         E[j] = (double *)(E + m) + j * n;
//     return E;
// }

// void free2D(double **arr)
// {
//     free(arr);
// }

// double MPI_Stats(double **E, int m, int n, double *_mx, int *_size)
// {
//     double mx = -1.0;
//     double l2 = 0.0;

// #pragma omp parallel for collapse(2) reduction(+ : l2) reduction(max : mx) private(int i, int j)
//     for (int j = 1; j <= m; j++)
//     {
//         for (int i = 1; i <= n; i++)
//         {
//             l2 += E[j][i] * E[j][i];
//             if (E[j][i] > mx)
//                 mx = E[j][i];
//         }
//     }
//     *_mx = mx;
//     *_size = m * n;
//     return l2;
// }

// void cmdLine(int argc, char *argv[], double *T, int *n, int *px, int *py,
//              int *plot_freq, int *no_comm, int *num_threads)
// {
//     *T = 1000.0;
//     *n = 200;
//     *px = 1;
//     *py = 1;
//     *plot_freq = 0;
//     *no_comm = 0;
//     *num_threads = 1;

//     for (int i = 1; i < argc; i++)
//     {
//         if (!strcmp(argv[i], "-t"))
//             *T = atof(argv[++i]);
//         else if (!strcmp(argv[i], "-n"))
//             *n = atoi(argv[++i]);
//         else if (!strcmp(argv[i], "-x"))
//             *px = atoi(argv[++i]);
//         else if (!strcmp(argv[i], "-y"))
//             *py = atoi(argv[++i]);
//         else if (!strcmp(argv[i], "-p"))
//             *plot_freq = atoi(argv[++i]);
//         else if (!strcmp(argv[i], "-nocomm"))
//             *no_comm = 1;
//         else if (!strcmp(argv[i], "-omp"))
//             *num_threads = atoi(argv[++i]);
//     }
// }

// void init_process_info(ProcessInfo *pinfo, int px, int py)
// {
//     MPI_Comm_size(MPI_COMM_WORLD, &pinfo->nprocs);
//     MPI_Comm_rank(MPI_COMM_WORLD, &pinfo->rank);

//     pinfo->px = px;
//     pinfo->py = py;
//     pinfo->col_id = pinfo->rank % px;
//     pinfo->row_id = pinfo->rank / px;
// }

// void alloc_domain(ProcessInfo *pinfo, int global_n, int global_m)
// {
//     pinfo->global_rows = global_m;
//     pinfo->global_cols = global_n;

//     int rows_per_proc = global_m / pinfo->py;
//     int cols_per_proc = global_n / pinfo->px;

//     pinfo->local_rows = rows_per_proc;
//     pinfo->local_cols = cols_per_proc;

//     if (pinfo->row_id == pinfo->py - 1)
//         pinfo->local_rows += global_m % pinfo->py;
//     if (pinfo->col_id == pinfo->px - 1)
//         pinfo->local_cols += global_n % pinfo->px;

//     pinfo->row_start = pinfo->row_id * rows_per_proc + 1;
//     pinfo->col_start = pinfo->col_id * cols_per_proc + 1;
// }

// void exchange_ghost_cells_y(double **E_prev, ProcessInfo *pinfo, int num_threads)
// {
//     if (pinfo->py == 1)
//         return;

//     int m = pinfo->local_rows;
//     int n = pinfo->local_cols;

//     MPI_Request req_send_down, req_recv_down, req_send_up, req_recv_up;

//     if (pinfo->row_id < pinfo->py - 1)
//     {
//         int neighbor = pinfo->rank + pinfo->px;
//         MPI_Isend(&E_prev[m][1], n, MPI_DOUBLE, neighbor, NB, MPI_COMM_WORLD, &req_send_down);
//         MPI_Irecv(&E_prev[m + 1][1], n, MPI_DOUBLE, neighbor, NB, MPI_COMM_WORLD, &req_recv_down);
//         MPI_Wait(&req_send_down, MPI_STATUS_IGNORE);
//         MPI_Wait(&req_recv_down, MPI_STATUS_IGNORE);
//     }

//     if (pinfo->row_id > 0)
//     {
//         int neighbor = pinfo->rank - pinfo->px;
//         MPI_Isend(&E_prev[1][1], n, MPI_DOUBLE, neighbor, NB, MPI_COMM_WORLD, &req_send_up);
//         MPI_Irecv(&E_prev[0][1], n, MPI_DOUBLE, neighbor, NB, MPI_COMM_WORLD, &req_recv_up);
//         MPI_Wait(&req_send_up, MPI_STATUS_IGNORE);
//         MPI_Wait(&req_recv_up, MPI_STATUS_IGNORE);
//     }
// }

// void exchange_ghost_cells_x(double **E_prev, ProcessInfo *pinfo, int num_threads)
// {
//     if (pinfo->px == 1)
//         return;

//     int m = pinfo->local_rows;
//     int n = pinfo->local_cols;

//     double *send_buf = (double *)malloc(m * sizeof(double));
//     double *recv_buf = (double *)malloc(m * sizeof(double));

//     MPI_Request req_send, req_recv;

//     if (pinfo->col_id < pinfo->px - 1)
//     {
//         int neighbor = pinfo->rank + 1;
// #pragma omp parallel for num_threads(num_threads)
//         for (int j = 1; j <= m; j++)
//             send_buf[j - 1] = E_prev[j][n];

//         MPI_Isend(send_buf, m, MPI_DOUBLE, neighbor, NC_B, MPI_COMM_WORLD, &req_send);
//         MPI_Irecv(recv_buf, m, MPI_DOUBLE, neighbor, NC_B, MPI_COMM_WORLD, &req_recv);
//         MPI_Wait(&req_recv, MPI_STATUS_IGNORE);

// #pragma omp parallel for num_threads(num_threads)
//         for (int j = 1; j <= m; j++)
//             E_prev[j][n + 1] = recv_buf[j - 1];

//         MPI_Wait(&req_send, MPI_STATUS_IGNORE);
//     }

//     if (pinfo->col_id > 0)
//     {
//         int neighbor = pinfo->rank - 1;
// #pragma omp parallel for num_threads(num_threads)
//         for (int j = 1; j <= m; j++)
//             send_buf[j - 1] = E_prev[j][1];

//         MPI_Isend(send_buf, m, MPI_DOUBLE, neighbor, NC_B, MPI_COMM_WORLD, &req_send);
//         MPI_Irecv(recv_buf, m, MPI_DOUBLE, neighbor, NC_B, MPI_COMM_WORLD, &req_recv);
//         MPI_Wait(&req_recv, MPI_STATUS_IGNORE);

// #pragma omp parallel for num_threads(num_threads)
//         for (int j = 1; j <= m; j++)
//             E_prev[j][0] = recv_buf[j - 1];

//         MPI_Wait(&req_send, MPI_STATUS_IGNORE);
//     }

//     free(send_buf);
//     free(recv_buf);
// }

// void apply_boundary_conditions(double **E_prev, int m, int n, int num_threads)
// {
// #pragma omp parallel for num_threads(num_threads)
//     for (int i = 1; i <= n; i++)
//     {
//         E_prev[0][i] = E_prev[2][i];
//         E_prev[m + 1][i] = E_prev[m - 1][i];
//     }

// #pragma omp parallel for num_threads(num_threads)
//     for (int j = 1; j <= m; j++)
//     {
//         E_prev[j][0] = E_prev[j][2];
//         E_prev[j][n + 1] = E_prev[j][n - 1];
//     }
// }

// void simulate(double **E, double **E_prev, double **R, double alpha, int n_global, int m_global,
//               double kk, double dt, double a, double epsilon, double M1, double M2, double b,
//               ProcessInfo *pinfo, int no_comm, int num_threads)
// {

//     int m = pinfo->local_rows;
//     int n = pinfo->local_cols;

//     if (!no_comm)
//     {
//         apply_boundary_conditions(E_prev, m, n, num_threads);
//         exchange_ghost_cells_y(E_prev, pinfo, num_threads);
//         exchange_ghost_cells_x(E_prev, pinfo, num_threads);
//     }

// // Solve PDE for excitation
// #pragma omp parallel for collapse(2) num_threads(num_threads)
//     for (int j = 1; j <= m; j++)
//     {
//         for (int i = 1; i <= n; i++)
//         {
//             E[j][i] = E_prev[j][i] + alpha * (E_prev[j][i + 1] + E_prev[j][i - 1] -
//                                               4 * E_prev[j][i] + E_prev[j + 1][i] + E_prev[j - 1][i]);
//         }
//     }

// // Solve ODE for excitation
// #pragma omp parallel for collapse(2) num_threads(num_threads)
//     for (int j = 1; j <= m; j++)
//     {
//         for (int i = 1; i <= n; i++)
//         {
//             E[j][i] = E[j][i] - dt * (kk * E[j][i] * (E[j][i] - a) * (E[j][i] - 1) +
//                                       E[j][i] * R[j][i]);
//         }
//     }

// // Solve ODE for recovery
// #pragma omp parallel for collapse(2) num_threads(num_threads)
//     for (int j = 1; j <= m; j++)
//     {
//         for (int i = 1; i <= n; i++)
//         {
//             R[j][i] = R[j][i] + dt * (epsilon + M1 * R[j][i] / (E[j][i] + M2)) *
//                                     (-R[j][i] - kk * E[j][i] * (E[j][i] - b - 1));
//         }
//     }
// }

// int main(int argc, char **argv)
// {
//     const double a = 0.1, b = 0.1, kk = 8.0, M1 = 0.07, M2 = 0.3, epsilon = 0.01, d = 5e-5;

//     double T;
//     int n, px, py, plot_freq, no_comm, num_threads;

//     cmdLine(argc, argv, &T, &n, &px, &py, &plot_freq, &no_comm, &num_threads);

//     MPI_Init(&argc, &argv);

//     ProcessInfo pinfo;
//     init_process_info(&pinfo, px, py);
//     alloc_domain(&pinfo, n, n);

//     double **E = alloc2D(pinfo.local_rows + 2, pinfo.local_cols + 2);
//     double **E_prev = alloc2D(pinfo.local_rows + 2, pinfo.local_cols + 2);
//     double **R = alloc2D(pinfo.local_rows + 2, pinfo.local_cols + 2);

// // Initialize
// #pragma omp parallel for collapse(2) num_threads(num_threads)
//     for (int j = 1; j <= pinfo.local_rows; j++)
//     {
//         for (int i = 1; i <= pinfo.local_cols; i++)
//         {
//             E_prev[j][i] = R[j][i] = 0.0;
//         }
//     }

// // Set initial excitation
// #pragma omp parallel for collapse(2) num_threads(num_threads)
//     for (int j = 1; j <= pinfo.local_rows; j++)
//     {
//         for (int i = 1; i <= pinfo.local_cols; i++)
//         {
//             int global_col = pinfo.col_start + i - 1;
//             if (global_col >= n / 2 + 1 && global_col <= n + 1)
//                 E_prev[j][i] = 1.0;
//         }
//     }

// // Set initial recovery
// #pragma omp parallel for collapse(2) num_threads(num_threads)
//     for (int j = 1; j <= pinfo.local_rows; j++)
//     {
//         for (int i = 1; i <= pinfo.local_cols; i++)
//         {
//             int global_row = pinfo.row_start + j - 1;
//             if (global_row >= n / 2 + 1 && global_row <= n + 1)
//                 R[j][i] = 1.0;
//         }
//     }

//     double dx = 1.0 / n;
//     double rp = kk * (b + 1) * (b + 1) / 4.0;
//     double dte = (dx * dx) / (d * 4.0 + (dx * dx) * (rp + kk));
//     double dtr = 1.0 / (epsilon + (M1 / M2) * rp);
//     double dt = (dte < dtr) ? 0.95 * dte : 0.95 * dtr;
//     double alpha = d * dt / (dx * dx);

//     if (pinfo.rank == 0)
//     {
//         printf("Grid Size       : %d\n", n);
//         printf("Duration of Sim : %.1f\n", T);
//         printf("Time step dt    : %.6f\n", dt);
//         printf("Process geometry: %d x %d\n", px, py);
//         printf("Threads/process : %d\n\n", num_threads);
//     }

//     double t0 = getTime();
//     double t = 0.0;
//     int niter = 0;

//     while (t < T)
//     {
//         t += dt;
//         niter++;

//         simulate(E, E_prev, R, alpha, n, n, kk, dt, a, epsilon, M1, M2, b,
//                  &pinfo, no_comm, num_threads);

//         MPI_Barrier(MPI_COMM_WORLD);

//         double **tmp = E;
//         E = E_prev;
//         E_prev = tmp;
//     }

//     double time_elapsed = getTime() - t0;
//     double Gflops = (double)(niter * 1E-9 * n * n * 28.0) / time_elapsed;
//     double BW = (double)(niter * 1E-9 * n * n * sizeof(double) * 4.0) / time_elapsed;

//     if (pinfo.rank == 0)
//     {
//         printf("Number of Iterations : %d\n", niter);
//         printf("Elapsed Time (sec)   : %.3f\n", time_elapsed);
//         printf("Sustained Gflops     : %.3f\n", Gflops);
//         printf("Sustained Bandwidth  : %.3f GB/sec\n\n", BW);
//     }

//     double localMx;
//     int localSize;
//     double localSquareSum = MPI_Stats(E_prev, pinfo.local_rows, pinfo.local_cols,
//                                       &localMx, &localSize);

//     double *rMx = NULL, *rSSum = NULL;
//     int *rSize = NULL;

//     if (pinfo.rank == 0)
//     {
//         rMx = (double *)malloc(pinfo.nprocs * sizeof(double));
//         rSize = (int *)malloc(pinfo.nprocs * sizeof(int));
//         rSSum = (double *)malloc(pinfo.nprocs * sizeof(double));
//     }

//     MPI_Gather(&localMx, 1, MPI_DOUBLE, rMx, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);
//     MPI_Gather(&localSize, 1, MPI_INT, rSize, 1, MPI_INT, 0, MPI_COMM_WORLD);
//     MPI_Gather(&localSquareSum, 1, MPI_DOUBLE, rSSum, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

//     if (pinfo.rank == 0)
//     {
//         double GMax = -1.0;
//         double l2norm = 0.0;
//         int totalSize = 0;

//         for (int i = 0; i < pinfo.nprocs; i++)
//         {
//             if (rMx[i] > GMax)
//                 GMax = rMx[i];
//             l2norm += rSSum[i];
//             totalSize += rSize[i];
//         }
//         l2norm = l2norm / totalSize;
//         l2norm = sqrt(l2norm);

//         printf("Max: %.6f, L2norm: %.6f\n", GMax, l2norm);

//         free(rMx);
//         free(rSize);
//         free(rSSum);
//     }

//     free2D(E);
//     free2D(E_prev);
//     free2D(R);

//     MPI_Finalize();
//     return 0;
// }

/*
 * Solves the Panfilov model using an explicit numerical scheme.
 * Based on code originally provided by Xing Cai, Simula Research Laboratory
 * and reimplementation by Scott B. Baden, UCSD
 *
 * Optimized MPI+OpenMP Implementation
 * Support for 1D and 2D processor geometries
 * Ghost cell communication with proper handling of non-uniform decomposition
 */

#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/time.h>
#include <mpi.h>
#include <omp.h>

#define NB 1
#define NC_B 2
#define kMicro 1.0e-6
#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct
{
    int rank, nprocs;
    int px, py;
    int row_id, col_id;
    int local_rows, local_cols;
    int global_rows, global_cols;
    int row_start, col_start;
} ProcessInfo;

double getTime()
{
    struct timeval TV;
    struct timezone TZ;
    const int RC = gettimeofday(&TV, &TZ);
    if (RC == -1)
    {
        fprintf(stderr, "ERROR: Bad call to gettimeofday\n");
        return -1;
    }
    return (double)TV.tv_sec + kMicro * (double)TV.tv_usec;
}

double **alloc2D(int m, int n)
{
    double **E = (double **)malloc(sizeof(double *) * m + sizeof(double) * m * n);
    assert(E);
    for (int j = 0; j < m; j++)
        E[j] = (double *)(E + m) + j * n;
    return E;
}

void free2D(double **arr)
{
    free(arr);
}

double MPI_Stats(double **E, int m, int n, double *_mx, int *_size)
{
    double mx = -1.0;
    double l2 = 0.0;
    int i, j;

#pragma omp parallel for collapse(2) reduction(+ : l2) reduction(max : mx) private(i, j)
    for (j = 1; j <= m; j++)
    {
        for (i = 1; i <= n; i++)
        {
            l2 += E[j][i] * E[j][i];
            if (E[j][i] > mx)
                mx = E[j][i];
        }
    }
    *_mx = mx;
    *_size = m * n;
    return l2;
}

void cmdLine(int argc, char *argv[], double *T, int *n, int *px, int *py,
             int *plot_freq, int *no_comm, int *num_threads)
{
    *T = 1000.0;
    *n = 200;
    *px = 1;
    *py = 1;
    *plot_freq = 0;
    *no_comm = 0;
    *num_threads = 1;

    for (int i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i], "-t"))
            *T = atof(argv[++i]);
        else if (!strcmp(argv[i], "-n"))
            *n = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-x"))
            *px = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-y"))
            *py = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-p"))
            *plot_freq = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-nocomm"))
            *no_comm = 1;
        else if (!strcmp(argv[i], "-omp"))
            *num_threads = atoi(argv[++i]);
    }
}

void init_process_info(ProcessInfo *pinfo, int px, int py)
{
    MPI_Comm_size(MPI_COMM_WORLD, &pinfo->nprocs);
    MPI_Comm_rank(MPI_COMM_WORLD, &pinfo->rank);

    pinfo->px = px;
    pinfo->py = py;
    pinfo->col_id = pinfo->rank % px;
    pinfo->row_id = pinfo->rank / px;
}

void alloc_domain(ProcessInfo *pinfo, int global_n, int global_m)
{
    pinfo->global_rows = global_m;
    pinfo->global_cols = global_n;

    int rows_per_proc = global_m / pinfo->py;
    int cols_per_proc = global_n / pinfo->px;

    pinfo->local_rows = rows_per_proc;
    pinfo->local_cols = cols_per_proc;

    if (pinfo->row_id == pinfo->py - 1)
        pinfo->local_rows += global_m % pinfo->py;
    if (pinfo->col_id == pinfo->px - 1)
        pinfo->local_cols += global_n % pinfo->px;

    pinfo->row_start = pinfo->row_id * rows_per_proc + 1;
    pinfo->col_start = pinfo->col_id * cols_per_proc + 1;
}

void exchange_ghost_cells_y(double **E_prev, ProcessInfo *pinfo, int num_threads)
{
    if (pinfo->py == 1)
        return;

    int m = pinfo->local_rows;
    int n = pinfo->local_cols;

    MPI_Request req_send_down, req_recv_down, req_send_up, req_recv_up;

    if (pinfo->row_id < pinfo->py - 1)
    {
        int neighbor = pinfo->rank + pinfo->px;
        MPI_Isend(&E_prev[m][1], n, MPI_DOUBLE, neighbor, NB, MPI_COMM_WORLD, &req_send_down);
        MPI_Irecv(&E_prev[m + 1][1], n, MPI_DOUBLE, neighbor, NB, MPI_COMM_WORLD, &req_recv_down);
        MPI_Wait(&req_send_down, MPI_STATUS_IGNORE);
        MPI_Wait(&req_recv_down, MPI_STATUS_IGNORE);
    }

    if (pinfo->row_id > 0)
    {
        int neighbor = pinfo->rank - pinfo->px;
        MPI_Isend(&E_prev[1][1], n, MPI_DOUBLE, neighbor, NB, MPI_COMM_WORLD, &req_send_up);
        MPI_Irecv(&E_prev[0][1], n, MPI_DOUBLE, neighbor, NB, MPI_COMM_WORLD, &req_recv_up);
        MPI_Wait(&req_send_up, MPI_STATUS_IGNORE);
        MPI_Wait(&req_recv_up, MPI_STATUS_IGNORE);
    }
}

void exchange_ghost_cells_x(double **E_prev, ProcessInfo *pinfo, int num_threads)
{
    if (pinfo->px == 1)
        return;

    int m = pinfo->local_rows;
    int n = pinfo->local_cols;
    int j;

    double *send_buf = (double *)malloc(m * sizeof(double));
    double *recv_buf = (double *)malloc(m * sizeof(double));

    MPI_Request req_send, req_recv;

    if (pinfo->col_id < pinfo->px - 1)
    {
        int neighbor = pinfo->rank + 1;
#pragma omp parallel for num_threads(num_threads) private(j)
        for (j = 1; j <= m; j++)
            send_buf[j - 1] = E_prev[j][n];

        MPI_Isend(send_buf, m, MPI_DOUBLE, neighbor, NC_B, MPI_COMM_WORLD, &req_send);
        MPI_Irecv(recv_buf, m, MPI_DOUBLE, neighbor, NC_B, MPI_COMM_WORLD, &req_recv);
        MPI_Wait(&req_recv, MPI_STATUS_IGNORE);

#pragma omp parallel for num_threads(num_threads) private(j)
        for (j = 1; j <= m; j++)
            E_prev[j][n + 1] = recv_buf[j - 1];

        MPI_Wait(&req_send, MPI_STATUS_IGNORE);
    }

    if (pinfo->col_id > 0)
    {
        int neighbor = pinfo->rank - 1;
#pragma omp parallel for num_threads(num_threads) private(j)
        for (j = 1; j <= m; j++)
            send_buf[j - 1] = E_prev[j][1];

        MPI_Isend(send_buf, m, MPI_DOUBLE, neighbor, NC_B, MPI_COMM_WORLD, &req_send);
        MPI_Irecv(recv_buf, m, MPI_DOUBLE, neighbor, NC_B, MPI_COMM_WORLD, &req_recv);
        MPI_Wait(&req_recv, MPI_STATUS_IGNORE);

#pragma omp parallel for num_threads(num_threads) private(j)
        for (j = 1; j <= m; j++)
            E_prev[j][0] = recv_buf[j - 1];

        MPI_Wait(&req_send, MPI_STATUS_IGNORE);
    }

    free(send_buf);
    free(recv_buf);
}

void apply_boundary_conditions(double **E_prev, int m, int n, int num_threads)
{
    int i, j;

#pragma omp parallel for num_threads(num_threads) private(i)
    for (i = 1; i <= n; i++)
    {
        E_prev[0][i] = E_prev[2][i];
        E_prev[m + 1][i] = E_prev[m - 1][i];
    }

#pragma omp parallel for num_threads(num_threads) private(j)
    for (j = 1; j <= m; j++)
    {
        E_prev[j][0] = E_prev[j][2];
        E_prev[j][n + 1] = E_prev[j][n - 1];
    }
}

void simulate(double **E, double **E_prev, double **R, double alpha, int n_global, int m_global,
              double kk, double dt, double a, double epsilon, double M1, double M2, double b,
              ProcessInfo *pinfo, int no_comm, int num_threads)
{

    int m = pinfo->local_rows;
    int n = pinfo->local_cols;
    int i, j;

    if (!no_comm)
    {
        apply_boundary_conditions(E_prev, m, n, num_threads);
        exchange_ghost_cells_y(E_prev, pinfo, num_threads);
        exchange_ghost_cells_x(E_prev, pinfo, num_threads);
    }

// Solve PDE for excitation
#pragma omp parallel for collapse(2) num_threads(num_threads) private(i, j)
    for (j = 1; j <= m; j++)
    {
        for (i = 1; i <= n; i++)
        {
            E[j][i] = E_prev[j][i] + alpha * (E_prev[j][i + 1] + E_prev[j][i - 1] -
                                              4 * E_prev[j][i] + E_prev[j + 1][i] + E_prev[j - 1][i]);
        }
    }

// Solve ODE for excitation
#pragma omp parallel for collapse(2) num_threads(num_threads) private(i, j)
    for (j = 1; j <= m; j++)
    {
        for (i = 1; i <= n; i++)
        {
            E[j][i] = E[j][i] - dt * (kk * E[j][i] * (E[j][i] - a) * (E[j][i] - 1) +
                                      E[j][i] * R[j][i]);
        }
    }

// Solve ODE for recovery
#pragma omp parallel for collapse(2) num_threads(num_threads) private(i, j)
    for (j = 1; j <= m; j++)
    {
        for (i = 1; i <= n; i++)
        {
            R[j][i] = R[j][i] + dt * (epsilon + M1 * R[j][i] / (E[j][i] + M2)) *
                                    (-R[j][i] - kk * E[j][i] * (E[j][i] - b - 1));
        }
    }
}

int main(int argc, char **argv)
{
    const double a = 0.1, b = 0.1, kk = 8.0, M1 = 0.07, M2 = 0.3, epsilon = 0.01, d = 5e-5;

    double T;
    int n, px, py, plot_freq, no_comm, num_threads;

    cmdLine(argc, argv, &T, &n, &px, &py, &plot_freq, &no_comm, &num_threads);

    MPI_Init(&argc, &argv);

    ProcessInfo pinfo;
    init_process_info(&pinfo, px, py);
    alloc_domain(&pinfo, n, n);

    double **E = alloc2D(pinfo.local_rows + 2, pinfo.local_cols + 2);
    double **E_prev = alloc2D(pinfo.local_rows + 2, pinfo.local_cols + 2);
    double **R = alloc2D(pinfo.local_rows + 2, pinfo.local_cols + 2);

    // Initialize
    int i, j;
#pragma omp parallel for collapse(2) num_threads(num_threads) private(i, j)
    for (j = 1; j <= pinfo.local_rows; j++)
    {
        for (i = 1; i <= pinfo.local_cols; i++)
        {
            E_prev[j][i] = R[j][i] = 0.0;
        }
    }

// Set initial excitation
#pragma omp parallel for collapse(2) num_threads(num_threads) private(i, j)
    for (j = 1; j <= pinfo.local_rows; j++)
    {
        for (i = 1; i <= pinfo.local_cols; i++)
        {
            int global_col = pinfo.col_start + i - 1;
            if (global_col >= n / 2 + 1 && global_col <= n + 1)
                E_prev[j][i] = 1.0;
        }
    }

// Set initial recovery
#pragma omp parallel for collapse(2) num_threads(num_threads) private(i, j)
    for (j = 1; j <= pinfo.local_rows; j++)
    {
        for (i = 1; i <= pinfo.local_cols; i++)
        {
            int global_row = pinfo.row_start + j - 1;
            if (global_row >= n / 2 + 1 && global_row <= n + 1)
                R[j][i] = 1.0;
        }
    }

    double dx = 1.0 / n;
    double rp = kk * (b + 1) * (b + 1) / 4.0;
    double dte = (dx * dx) / (d * 4.0 + (dx * dx) * (rp + kk));
    double dtr = 1.0 / (epsilon + (M1 / M2) * rp);
    double dt = (dte < dtr) ? 0.95 * dte : 0.95 * dtr;
    double alpha = d * dt / (dx * dx);

    if (pinfo.rank == 0)
    {
        printf("Grid Size       : %d\n", n);
        printf("Duration of Sim : %.1f\n", T);
        printf("Time step dt    : %.6f\n", dt);
        printf("Process geometry: %d x %d\n", px, py);
        printf("Threads/process : %d\n\n", num_threads);
    }

    double t0 = getTime();
    double t = 0.0;
    int niter = 0;

    while (t < T)
    {
        t += dt;
        niter++;

        simulate(E, E_prev, R, alpha, n, n, kk, dt, a, epsilon, M1, M2, b,
                 &pinfo, no_comm, num_threads);

        MPI_Barrier(MPI_COMM_WORLD);

        double **tmp = E;
        E = E_prev;
        E_prev = tmp;
    }

    double time_elapsed = getTime() - t0;
    double Gflops = (double)(niter * 1E-9 * n * n * 28.0) / time_elapsed;
    double BW = (double)(niter * 1E-9 * n * n * sizeof(double) * 4.0) / time_elapsed;

    if (pinfo.rank == 0)
    {
        printf("Number of Iterations : %d\n", niter);
        printf("Elapsed Time (sec)   : %.3f\n", time_elapsed);
        printf("Sustained Gflops     : %.3f\n", Gflops);
        printf("Sustained Bandwidth  : %.3f GB/sec\n\n", BW);
    }

    double localMx;
    int localSize;
    double localSquareSum = MPI_Stats(E_prev, pinfo.local_rows, pinfo.local_cols,
                                      &localMx, &localSize);

    double *rMx = NULL, *rSSum = NULL;
    int *rSize = NULL;

    if (pinfo.rank == 0)
    {
        rMx = (double *)malloc(pinfo.nprocs * sizeof(double));
        rSize = (int *)malloc(pinfo.nprocs * sizeof(int));
        rSSum = (double *)malloc(pinfo.nprocs * sizeof(double));
    }

    MPI_Gather(&localMx, 1, MPI_DOUBLE, rMx, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Gather(&localSize, 1, MPI_INT, rSize, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Gather(&localSquareSum, 1, MPI_DOUBLE, rSSum, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    if (pinfo.rank == 0)
    {
        double GMax = -1.0;
        double l2norm = 0.0;
        int totalSize = 0;

        for (int i = 0; i < pinfo.nprocs; i++)
        {
            if (rMx[i] > GMax)
                GMax = rMx[i];
            l2norm += rSSum[i];
            totalSize += rSize[i];
        }
        l2norm = l2norm / totalSize;
        l2norm = sqrt(l2norm);

        printf("Max: %.6f, L2norm: %.6f\n", GMax, l2norm);

        free(rMx);
        free(rSize);
        free(rSSum);
    }

    free2D(E);
    free2D(E_prev);
    free2D(R);

    MPI_Finalize();
    return 0;
}