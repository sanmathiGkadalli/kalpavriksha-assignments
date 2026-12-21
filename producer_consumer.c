#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

int *buffer;
int capacity;
int front = 0, rear = 0, count = 0;
int totalConsumed = 0;
long long sum = 0;
int N, P, C;
int *arr;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;

// Initialize the buffer
void initializeBuffer(int size)
{
    capacity = size;
    buffer = (int *)malloc(capacity * sizeof(int));
    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&not_full, NULL);
    pthread_cond_init(&not_empty, NULL);
}

// Insert an element into the buffer
void insert(int value)
{
    pthread_mutex_lock(&mutex);
    while(count == capacity)
    {
        pthread_cond_wait(&not_full, &mutex);
    }
    buffer[rear] = value;
    rear = (rear + 1) % capacity;
    count++;
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
}

// Remove an element from the buffer
int removeElement()
{
    pthread_mutex_lock(&mutex);
    while(count == 0)
    {
        pthread_cond_wait(&not_empty, &mutex);
    }
    int value = buffer[front];
    front = (front + 1) % capacity;
    count--;
    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&mutex);
    return value;
}

// Producer thread function
void *produce(void *arg)
{
    int id = *(int *)arg;

    // Divide elements among producers
    int start = (id * N) / P;
    int end = ((id + 1) * N) / P;
    for(int i = start; i < end; i++)
    {
        insert(arr[i]);
    }
    return NULL;
}

// Consumer thread function
void *consume(void *arg)
{
    while(1)
    {
        pthread_mutex_lock(&mutex);

        // Stop when all elements are consumed
        if(totalConsumed == N)
        {
            pthread_mutex_unlock(&mutex);
            break;
        }

        // Wait if buffer is empty
        while(count == 0)
        {
            if(totalConsumed == N)
            {
                pthread_mutex_unlock(&mutex);
                return NULL;
            }
            pthread_cond_wait(&not_empty, &mutex);
        }
        int value = buffer[front];
        front = (front + 1) % capacity;
        count--;
        totalConsumed++;
        sum += value;
        pthread_cond_signal(&not_full);

        // Wake other consumers if work is finished
        if(totalConsumed == N)
        {
            pthread_cond_broadcast(&not_empty);
        }
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

// Destroy buffer and synchronization tools
void destroyBuffer()
{
    free(buffer);
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);
}

int main()
{
    scanf("%d %d %d %d", &N, &P, &C, &capacity);
    arr = (int *)malloc(N * sizeof(int));
    for(int i = 0; i < N; i++)
    {
        scanf("%d", &arr[i]);
    }
    initializeBuffer(capacity);
    pthread_t producers[P];
    pthread_t consumers[C];
    int producerIds[P];

    // Create consumer threads
    for(int i = 0; i < C; i++)
    {
        pthread_create(&consumers[i], NULL, consume, NULL);
    }

    // Create producer threads
    for(int i = 0; i < P; i++)
    {
        producerIds[i] = i;
        pthread_create(&producers[i], NULL, produce, &producerIds[i]);
    }

    // Wait for producer threads
    for(int i = 0; i < P; i++)
    {
        pthread_join(producers[i], NULL);
    }

    // Wait for consumer threads
    for(int i = 0; i < C; i++)
    {
        pthread_join(consumers[i], NULL);
    }

    printf("Total elements consumed: %d\n", totalConsumed);
    printf("Sum of elements: %lld\n", sum);
    free(arr);
    destroyBuffer();
    return 0;
}