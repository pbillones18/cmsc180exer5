#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <math.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

#include <pthread.h>
#include <sched.h>

#define MAX_SLAVES 100
#define MAX_THREADS 64
// #define Q 3
// q=(n/2 > (((10*7+6)*n/100 < 3*n/4?(10*7+6)*n/100: 3*n/4)))? n/2 : (((10*7+6)*n/100 < 3*n/4?(10*7+6)*n/100: 3*n/4));

typedef struct {
    char ip[64];
    int port;
} SlaveInfo;

/* =========================================================
   THREAD DATA
========================================================= */

typedef struct {

    int thread_id;
    int core_id;

    int start_row;
    int end_row;

    int rows;
    int cols;

    int *matrix;

    double *partial_p;

} ThreadData;

/* =========================================================
   SEND ALL
========================================================= */

int send_all(int socket, void *buffer, size_t length) {

    char *ptr = (char *)buffer;

    while (length > 0) {

        ssize_t sent = send(socket, ptr, length, 0);

        if (sent <= 0)
            return -1;

        ptr += sent;
        length -= sent;
    }

    return 0;
}

/* =========================================================
   RECV ALL
========================================================= */

int recv_all(int socket, void *buffer, size_t length) {

    char *ptr = (char *)buffer;

    while (length > 0) {

        ssize_t received = recv(socket, ptr, length, 0);

        if (received <= 0)
            return -1;

        ptr += received;
        length -= received;
    }

    return 0;
}

/* =========================================================
   THREAD FUNCTION
========================================================= */

void *compute_moving_average(void *arg) {

    ThreadData *data = (ThreadData *)arg;

    /* ==============================================
       CORE AFFINITY
    ============================================== */

    cpu_set_t cpuset;

    CPU_ZERO(&cpuset);
    CPU_SET(data->core_id, &cpuset);

    pthread_setaffinity_np(
        pthread_self(),
        sizeof(cpu_set_t),
        &cpuset
    );

    printf("Thread %d pinned to core %d\n",
           data->thread_id,
           data->core_id);

    /* ==============================================
       COMPUTE
    ============================================== */

    // for (int row = data->start_row;
    //      row < data->end_row;
    //      row++) {

    //     double totalMA = 0.0;
    //     int count = 0;

    //     for (int col = 0;
    //          col <= data->cols - Q;
    //          col++) {

    //         double sum = 0.0;

    //         for (int k = 0; k < Q; k++) {

    //             sum += data->matrix[
    //                 row * data->cols +
    //                 (col + k)
    //             ];
    //         }

    //         double movingAverage = sum / Q;

    //         totalMA += movingAverage;

    //         count++;
    //     }

    //     if (count > 0)
    //         data->partial_p[row] =
    //             totalMA / count;
    //     else
    //         data->partial_p[row] = 0;
    // }
    int q =
 q=(data->cols/2 > (((10*7+6)*data->cols/100 < 3*data->cols/4?(10*7+6)*data->cols/100: 3*data->cols/4)))? data->cols/2 : (((10*7+6)*data->cols/100 < 3*data->cols/4?(10*7+6)*data->cols/100: 3*data->cols/4));


for (int row = data->start_row;
     row < data->end_row;
     row++) {

    double squared_errors_sum = 0;

    for (int j = q;
         j < data->cols;
         j++) {

        double current_ma_sum = 0;

        for (int k = j - q;
             k <= j - 1;
             k++) {

            current_ma_sum +=
                data->matrix[
                    row * data->cols + k
                ];
        }

        double ma_estimate =
            current_ma_sum / q;

        double error =

            (double)data->matrix[
                row * data->cols + j
            ]

            -

            ma_estimate;

        squared_errors_sum +=
            (error * error);
    }

    data->partial_p[row] =

        sqrt(squared_errors_sum)

        /

        (data->cols - q);
}

    pthread_exit(NULL);
}

/* =========================================================
   MAIN
========================================================= */

int main(int argc, char *argv[]) {

    if (argc != 4) {

        printf("\nUsage:\n");
        printf("./exer5 <n> <port> <status>\n\n");

        printf("status:\n");
        printf("0 = master\n");
        printf("1 = slave\n\n");

        return 1;
    }

    signal(SIGPIPE, SIG_IGN);

    srand(time(NULL));

    int n = atoi(argv[1]);
    int myPort = atoi(argv[2]);
    int status = atoi(argv[3]);

    /* =====================================================
       READ CONFIG
    ===================================================== */

    FILE *fp = fopen("config.txt", "r");

    if (fp == NULL) {
        perror("config.txt");
        return 1;
    }

    int t;

    fscanf(fp, "%d", &t);

    SlaveInfo slaves[MAX_SLAVES];

    for (int i = 0; i < t; i++) {

        fscanf(fp,
               "%s %d",
               slaves[i].ip,
               &slaves[i].port);
    }

    fclose(fp);

    /* =====================================================
       SLAVE
    ===================================================== */

    if (status == 1) {

        int server_fd, client_socket;

        struct sockaddr_in server_addr;

        server_fd =
            socket(AF_INET,
                   SOCK_STREAM,
                   0);

        int opt = 1;

        setsockopt(server_fd,
                   SOL_SOCKET,
                   SO_REUSEADDR,
                   &opt,
                   sizeof(opt));

        server_addr.sin_family = AF_INET;
        server_addr.sin_addr.s_addr = INADDR_ANY;
        server_addr.sin_port = htons(myPort);

        if (bind(server_fd,
                 (struct sockaddr *)&server_addr,
                 sizeof(server_addr)) < 0) {

            perror("bind");
            return 1;
        }

        listen(server_fd, 5);

        printf("Slave listening on port %d...\n",
               myPort);

        client_socket =
            accept(server_fd,
                   NULL,
                   NULL);

        if (client_socket < 0) {
            perror("accept");
            return 1;
        }

        int recv_rows;
        int recv_cols;

        recv_all(client_socket,
                 &recv_rows,
                 sizeof(int));

        recv_all(client_socket,
                 &recv_cols,
                 sizeof(int));

        printf("Received submatrix: %d x %d\n",
               recv_rows,
               recv_cols);

        int *recv_matrix =
            malloc(recv_rows *
                   recv_cols *
                   sizeof(int));

        recv_all(client_socket,
                 recv_matrix,
                 recv_rows *
                 recv_cols *
                 sizeof(int));

        /* ==============================================
           THREAD SETUP
        ============================================== */

        int total_cores =
            sysconf(_SC_NPROCESSORS_ONLN);

        int num_threads =
            total_cores - 1;

        if (num_threads < 1)
            num_threads = 1;

        if (num_threads > MAX_THREADS)
            num_threads = MAX_THREADS;

        printf("Using %d worker threads\n",
               num_threads);

        pthread_t threads[MAX_THREADS];

        ThreadData threadData[MAX_THREADS];

        double *partial_p =
            malloc(recv_rows *
                   sizeof(double));

        struct timeval comp1, comp2;

        gettimeofday(&comp1, NULL);

        int rows_per_thread =
            recv_rows / num_threads;

        int extra =
            recv_rows % num_threads;

        int current_row = 0;

        /* ==============================================
           CREATE THREADS
        ============================================== */

        for (int i = 0; i < num_threads; i++) {

            int assigned_rows =
                rows_per_thread;

            if (i < extra)
                assigned_rows++;

            threadData[i].thread_id = i;

            threadData[i].core_id =
                i % total_cores;

            threadData[i].start_row =
                current_row;

            threadData[i].end_row =
                current_row + assigned_rows;

            threadData[i].rows =
                recv_rows;

            threadData[i].cols =
                recv_cols;

            threadData[i].matrix =
                recv_matrix;

            threadData[i].partial_p =
                partial_p;

            pthread_create(
                &threads[i],
                NULL,
                compute_moving_average,
                &threadData[i]
            );

            current_row += assigned_rows;
        }

        /* ==============================================
           JOIN THREADS
        ============================================== */

        for (int i = 0; i < num_threads; i++) {

            pthread_join(
                threads[i],
                NULL
            );
        }

        gettimeofday(&comp2, NULL);

        double computation_time =

            (comp2.tv_sec - comp1.tv_sec)

            +

            (comp2.tv_usec - comp1.tv_usec)
            / 1000000.0;

        printf("\n[SLAVE %d]\n",
               myPort);

        printf("Computation Time = %lf seconds\n",
               computation_time);

        /* ==============================================
           SEND RESULTS BACK
        ============================================== */

        send_all(client_socket,
                 partial_p,
                 recv_rows *
                 sizeof(double));

        send_all(client_socket,
                 &computation_time,
                 sizeof(double));

        free(recv_matrix);
        free(partial_p);

        close(client_socket);
        close(server_fd);

        return 0;
    }

    /* =====================================================
       MASTER
    ===================================================== */

    if (status == 0) {

        int socks[MAX_SLAVES];

        /* ==============================================
           CONNECT TO SLAVES
        ============================================== */

        for (int i = 0; i < t; i++) {

            socks[i] =
                socket(AF_INET,
                       SOCK_STREAM,
                       0);

            struct sockaddr_in slave_addr;

            slave_addr.sin_family = AF_INET;

            slave_addr.sin_port =
                htons(slaves[i].port);

            inet_pton(AF_INET,
                       slaves[i].ip,
                       &slave_addr.sin_addr);

            printf("Connecting to %s:%d...\n",
                   slaves[i].ip,
                   slaves[i].port);

            while (connect(
                socks[i],
                (struct sockaddr *)&slave_addr,
                sizeof(slave_addr)
            ) < 0);

            printf("Connected to slave %d\n",
                   i);
        }

        /* ==============================================
           GENERATE MATRIX
        ============================================== */

        int *matrix =
            malloc(n * n * sizeof(int));

        for (int i = 0; i < n * n; i++) {

            matrix[i] = rand() % 100;
        }

        double *final_p =
            malloc(n * sizeof(double));

        int rows_per_slave[MAX_SLAVES];

        struct timeval t1, t2;

        gettimeofday(&t1, NULL);

        /* ==============================================
           DISTRIBUTE MATRIX
        ============================================== */

        int start_row = 0;

        for (int s = 0; s < t; s++) {

            int sub_rows = n / t;

            if (s < n % t)
                sub_rows++;

            rows_per_slave[s] = sub_rows;

            printf("Sending %d rows to slave %d\n",
                   sub_rows,
                   s);

            send_all(socks[s],
                     &sub_rows,
                     sizeof(int));

            send_all(socks[s],
                     &n,
                     sizeof(int));

            int *submatrix_ptr =
                &matrix[start_row * n];

            send_all(socks[s],
                     submatrix_ptr,
                     sub_rows *
                     n *
                     sizeof(int));

            start_row += sub_rows;
        }

        /* ==============================================
           RECEIVE RESULTS
        ============================================== */

        int current_row = 0;

        double max_slave_time = 0;

        for (int s = 0; s < t; s++) {

            int sub_rows =
                rows_per_slave[s];

            recv_all(socks[s],
                     &final_p[current_row],
                     sub_rows *
                     sizeof(double));

            double slave_time;

            recv_all(socks[s],
                     &slave_time,
                     sizeof(double));

            if (slave_time > max_slave_time)
                max_slave_time = slave_time;

            current_row += sub_rows;

            close(socks[s]);
        }

        gettimeofday(&t2, NULL);

        double total_runtime =

            (t2.tv_sec - t1.tv_sec)

            +

            (t2.tv_usec - t1.tv_usec)
            / 1000000.0;

        /* ==============================================
           OUTPUT
        ============================================== */

        printf("\n===================================\n");

        printf("MASTER TOTAL RUNTIME = %lf seconds\n",
               total_runtime);

        printf("MAX SLAVE COMPUTATION TIME = %lf seconds\n",
               max_slave_time);

        printf("===================================\n");

        printf("\nSample p values:\n");

        for (int i = 0;
             i < 10 && i < n;
             i++) {

            printf("p[%d] = %lf\n",
                   i,
                   final_p[i]);
        }

        free(matrix);
        free(final_p);
    }

    return 0;
}