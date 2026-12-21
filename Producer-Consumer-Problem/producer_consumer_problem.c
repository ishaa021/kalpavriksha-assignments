#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

struct Buffer {
    int *buffer;
    int front;
    int rear;
    int count;
    int capacity;

    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
};

struct ProducerData {
    struct Buffer *b;
    int *values;
    int start;
    int end;
};

struct ConsumerData {
    struct Buffer *b;
    int *total;
    int *sum;
};

void initializeBuffer(struct Buffer *b, int capacity)
{
    b->buffer = malloc(capacity * sizeof(int));

    if(b->buffer == NULL)
    {
        exit(1);
    }

    b->front = 0;
    b->rear = 0;
    b->count = 0;
    b->capacity = capacity;

    pthread_mutex_init(&b->mutex, NULL);
    pthread_cond_init(&b->not_full, NULL);
    pthread_cond_init(&b->not_empty, NULL);
}

void insert(struct Buffer *b, int value)
{
    pthread_mutex_lock(&b->mutex);

    while(b->count == b->capacity)
    {
        pthread_cond_wait(&b->not_full, &b->mutex);
    }

    b->buffer[b->rear] = value;
    b->rear = (b->rear + 1) % b->capacity;
    b->count++;

    pthread_cond_signal(&b->not_empty);
    pthread_mutex_unlock(&b->mutex);
}

int removeItem(struct Buffer *b)
{
    pthread_mutex_lock(&b->mutex);

    while(b->count == 0)
    {
        pthread_cond_wait(&b->not_empty, &b->mutex);
    }

    int value = b->buffer[b->front];

    b->front = (b->front + 1) % b->capacity;
    b->count--;

    pthread_cond_signal(&b->not_full);
    pthread_mutex_unlock(&b->mutex);

    return value;
}

void *produce(void *arg)
{
    struct ProducerData *data = (struct ProducerData *)arg;

    for(int i = data->start; i < data->end; i++)
    {
        insert(data->b, data->values[i]);
    }

    return NULL;
}

void *consume(void *arg)
{
    struct ConsumerData *data = (struct ConsumerData *)arg;

    while(1)
    {
        int value = removeItem(data->b);

        if(value == -1)
        {
            break;
        }

        pthread_mutex_lock(&data->b->mutex);

        (*data->total)++;
        (*data->sum) += value;

        pthread_mutex_unlock(&data->b->mutex);
    }

    return NULL;
}

void destroyBuffer(struct Buffer *b)
{
    free(b->buffer);
    pthread_mutex_destroy(&b->mutex);
    pthread_cond_destroy(&b->not_full);
    pthread_cond_destroy(&b->not_empty);
}

int main()
{
    int N, P, C, S;

    scanf("%d %d %d %d", &N, &P, &C, &S);

    int values[N];

    for(int i = 0; i < N; i++)
    {
        scanf("%d", &values[i]);
    }

    struct Buffer b;

    initializeBuffer(&b, S);

    pthread_t producers[P], consumers[C];

    struct ProducerData pd[P];
    struct ConsumerData cd[C];

    int total = 0;
    int sum = 0;
    int start = 0;

    for(int i = 0; i < P; i++)
    {
        int elements = N / P;

        if(i < N % P)
        {
            elements++;
        }

        pd[i].b = &b;
        pd[i].values = values;
        pd[i].start = start;
        pd[i].end = start + elements;
        start += elements;

        pthread_create(&producers[i], NULL, produce, &pd[i]);
    }

    for(int i = 0; i < C; i++)
    {
        cd[i].b = &b;
        cd[i].total = &total;
        cd[i].sum = &sum;

        pthread_create(&consumers[i], NULL, consume, &cd[i]);
    }

    for(int i = 0; i < P; i++)
    {
        pthread_join(producers[i], NULL);
    }

    for(int i = 0; i < C; i++)
    {
        insert(&b, -1);
    }

    for(int i = 0; i < C; i++)
    {
        pthread_join(consumers[i], NULL);
    }

    printf("Total elements consumed: %d\n", total);
    printf("Sum of elements: %d\n", sum);

    destroyBuffer(&b);

    return 0;
}