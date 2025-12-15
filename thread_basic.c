// thread/02_thread_basic.c
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

typedef struct {
    int tid;
    int loops;
} Args;

void* worker(void* arg) {
    Args* a = (Args*)arg;
    for (int i = 0; i < a->loops; i++) {
        printf("[thread %d] i=%d\n", a->tid, i);
        usleep(200 * 1000);
    }
    // 동적할당 없이 간단히 종료값 리턴(정수 -> 포인터 캐스팅)
    return (void*)(long)(a->tid * 100);
}

int main(int argc, char* argv[]) {
    int n = 3, loops = 5;
    if (argc >= 2) n = atoi(argv[1]);
    if (argc >= 3) loops = atoi(argv[2]);

    pthread_t* th = malloc(sizeof(pthread_t) * n);
    Args* args = malloc(sizeof(Args) * n);

    for (int i = 0; i < n; i++) {
        args[i].tid = i;
        args[i].loops = loops;
        if (pthread_create(&th[i], NULL, worker, &args[i]) != 0) {
            perror("pthread_create");
            exit(1);
        }
    }

    for (int i = 0; i < n; i++) {
        void* ret;
        pthread_join(th[i], &ret);
        printf("[main] thread %d returned %ld\n", i, (long)ret);
    }

    free(th);
    free(args);
    return 0;
}

