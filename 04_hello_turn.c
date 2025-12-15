// thread/04_hello_turn.c
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t  cv  = PTHREAD_COND_INITIALIZER;

int turn = 0; // 0이면 parent 차례, 1이면 child 차례
int loops = 10;

void* parent_thread(void* arg) {
    (void)arg;
    for (int i = 0; i < loops; i++) {
        pthread_mutex_lock(&mtx);
        while (turn != 0) {
            pthread_cond_wait(&cv, &mtx);
        }
        printf("hello parent (%d)\n", i);
        turn = 1;
        pthread_cond_signal(&cv);
        pthread_mutex_unlock(&mtx);
        sleep(1);
    }
    return NULL;
}

void* child_thread(void* arg) {
    (void)arg;
    for (int i = 0; i < loops; i++) {
        pthread_mutex_lock(&mtx);
        while (turn != 1) {
            pthread_cond_wait(&cv, &mtx);
        }
        printf("hello child  (%d)\n", i);
        turn = 0;
        pthread_cond_signal(&cv);
        pthread_mutex_unlock(&mtx);
        sleep(1);
    }
    return NULL;
}

int main() {
    pthread_t p, c;
    pthread_create(&p, NULL, parent_thread, NULL);
    pthread_create(&c, NULL, child_thread, NULL);

    pthread_join(p, NULL);
    pthread_join(c, NULL);
    return 0;
}

