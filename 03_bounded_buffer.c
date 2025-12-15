// thread/03_bounded_buffer.c
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define BUF_SIZE 8   // 제한 버퍼 크기
#define TOTAL_ITEMS 40

typedef struct {
    int buf[BUF_SIZE];
    int in, out, count;
    pthread_mutex_t mtx;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} BoundedBuffer;

BoundedBuffer bb;

void bb_init(BoundedBuffer* b) {
    b->in = b->out = b->count = 0;
    pthread_mutex_init(&b->mtx, NULL);
    pthread_cond_init(&b->not_full, NULL);
    pthread_cond_init(&b->not_empty, NULL);
}

void bb_put(BoundedBuffer* b, int item, int prod_id) {
    pthread_mutex_lock(&b->mtx);

    while (b->count == BUF_SIZE) {
        // 버퍼가 꽉 찼으면 생산자는 not_full 될 때까지 대기
        pthread_cond_wait(&b->not_full, &b->mtx);
    }

    b->buf[b->in] = item;
    b->in = (b->in + 1) % BUF_SIZE;
    b->count++;

    printf("[PROD %d] put %d (count=%d)\n", prod_id, item, b->count);

    // 소비자 깨우기
    pthread_cond_signal(&b->not_empty);
    pthread_mutex_unlock(&b->mtx);
}

int bb_get(BoundedBuffer* b, int cons_id) {
    pthread_mutex_lock(&b->mtx);

    while (b->count == 0) {
        // 버퍼가 비었으면 소비자는 not_empty 될 때까지 대기
        pthread_cond_wait(&b->not_empty, &b->mtx);
    }

    int item = b->buf[b->out];
    b->out = (b->out + 1) % BUF_SIZE;
    b->count--;

    printf("    [CONS %d] got %d (count=%d)\n", cons_id, item, b->count);

    // 생산자 깨우기
    pthread_cond_signal(&b->not_full);
    pthread_mutex_unlock(&b->mtx);

    return item;
}

typedef struct {
    int id;
    int items_to_make;
} ProdArgs;

typedef struct {
    int id;
} ConsArgs;

pthread_mutex_t global_mtx = PTHREAD_MUTEX_INITIALIZER;
int produced_total = 0;
int consumed_total = 0;

void* producer(void* arg) {
    ProdArgs* a = (ProdArgs*)arg;

    while (1) {
        pthread_mutex_lock(&global_mtx);
        if (produced_total >= TOTAL_ITEMS) {
            pthread_mutex_unlock(&global_mtx);
            break;
        }
        int item = ++produced_total; // 1..TOTAL_ITEMS
        pthread_mutex_unlock(&global_mtx);

        bb_put(&bb, item, a->id);
        usleep(100 * 1000);
    }
    return NULL;
}

void* consumer(void* arg) {
    ConsArgs* a = (ConsArgs*)arg;

    while (1) {
        pthread_mutex_lock(&global_mtx);
        if (consumed_total >= TOTAL_ITEMS) {
            pthread_mutex_unlock(&global_mtx);
            break;
        }
        pthread_mutex_unlock(&global_mtx);

        int item = bb_get(&bb, a->id);

        pthread_mutex_lock(&global_mtx);
        consumed_total++;
        pthread_mutex_unlock(&global_mtx);

        (void)item;
        usleep(150 * 1000);
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    int P = 2, C = 2;
    if (argc >= 2) P = atoi(argv[1]);
    if (argc >= 3) C = atoi(argv[2]);

    bb_init(&bb);

    pthread_t* pt = malloc(sizeof(pthread_t) * P);
    pthread_t* ct = malloc(sizeof(pthread_t) * C);
    ProdArgs* pa = malloc(sizeof(ProdArgs) * P);
    ConsArgs* ca = malloc(sizeof(ConsArgs) * C);

    for (int i = 0; i < P; i++) {
        pa[i].id = i;
        pa[i].items_to_make = 0;
        pthread_create(&pt[i], NULL, producer, &pa[i]);
    }
    for (int i = 0; i < C; i++) {
        ca[i].id = i;
        pthread_create(&ct[i], NULL, consumer, &ca[i]);
    }

    for (int i = 0; i < P; i++) pthread_join(pt[i], NULL);
    for (int i = 0; i < C; i++) pthread_join(ct[i], NULL);

    free(pt); free(ct); free(pa); free(ca);
    printf("DONE: produced=%d consumed=%d\n", produced_total, consumed_total);
    return 0;
}
