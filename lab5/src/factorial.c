#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>

typedef struct {
    int start;
    int end;
    long long mod;
    long long local_result;
} ThreadData;

long long global_result = 1;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void* compute_partial_factorial(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    long long local_res = 1;

    for (int i = data->start; i <= data->end; i++) {
        local_res = (local_res * i) % data->mod;
    }

    data->local_result = local_res;

    pthread_mutex_lock(&mutex);
    global_result = (global_result * data->local_result) % data->mod;
    pthread_mutex_unlock(&mutex);

    return NULL;
}

int main(int argc, char *argv[]) {
    int k = 0, pnum = 0;
    long long mod = 1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-k") == 0 && i + 1 < argc) {
            k = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--pnum") == 0 && i + 1 < argc) {
            pnum = atoi(argv[++i]);
        } else if (strncmp(argv[i], "--pnum=", 7) == 0) {
            pnum = atoi(argv[i] + 7);
        } else if (strcmp(argv[i], "--mod") == 0 && i + 1 < argc) {
            mod = atoll(argv[++i]);
        } else if (strncmp(argv[i], "--mod=", 6) == 0) {
            mod = atoll(argv[i] + 6);
        }
    }

    if (k < 0 || pnum <= 0 || mod <= 0) {
        printf("Использование: %s -k <число> --pnum=<потоки> --mod=<модуль>\n", argv[0]);
        printf("Пример: %s -k 10 --pnum=4 --mod=10\n", argv[0]);
        return 1;
    }

    if (k == 0) {
        printf("0! mod %lld = 1\n", mod);
        return 0;
    }

    if (pnum > k) {
        pnum = k;
    }

    pthread_t threads[pnum];
    ThreadData thread_data[pnum];
    int chunk_size = k / pnum;
    int remainder = k % pnum;
    int current_start = 1;

    for (int i = 0; i < pnum; i++) {
        int current_end = current_start + chunk_size + (i < remainder ? 1 : 0) - 1;
        
        if (current_start > current_end) {
            current_end = current_start;
        }

        thread_data[i].start = current_start;
        thread_data[i].end = current_end;
        thread_data[i].mod = mod;
        thread_data[i].local_result = 1;

        if (pthread_create(&threads[i], NULL, compute_partial_factorial, &thread_data[i]) != 0) {
            perror("pthread_create");
            exit(1);
        }

        current_start = current_end + 1;
    }

    for (int i = 0; i < pnum; i++) {
        if (pthread_join(threads[i], NULL) != 0) {
            perror("pthread_join");
            exit(1);
        }
    }

    printf("Результат: %d! mod %lld = %lld\n", k, mod, global_result);

    return 0;
}