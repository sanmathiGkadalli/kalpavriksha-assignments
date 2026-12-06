#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#define SIZE 100
#define USE_SLEEP 1

// Process Control Block
struct PCB
{
    int pid;
    char name[30];
    int burst;
    int remaining;
    int io_start;
    int io_duration;
    int io_remaining;
    int executed;
    int io_done;
    int completion_time;
    int killed;
    int kill_time;
    int order;
    char state[15];
    struct PCB *next;
    struct PCB *hashNext;
};

// Queue structure
struct Queue
{
    struct PCB *front;
    struct PCB *rear;
};

// Kill event structure
struct Kill
{
    int pid;
    int time;
};

// Global HashMap
struct PCB *hashMap[SIZE];

// Queues
struct Queue ready, waiting, terminated;

// Process list
struct PCB *processes[SIZE];

struct Kill kills[SIZE];
int n = 0;
int killCount = 0;

// Queue functions
void initQueue(struct Queue *q)
{
    q->front = NULL;
    q->rear = NULL;
}

int isEmpty(struct Queue *q)
{
    return q->front == NULL;
}

void enqueue(struct Queue *q, struct PCB *p)
{
    p->next = NULL;
    if(q->rear == NULL)
    {
        q->front = p;
        q->rear = p;
    }
    else
    {
        q->rear->next = p;
        q->rear = p;
    }
}

struct PCB *dequeue(struct Queue *q)
{
    if(isEmpty(q))
    {
        return NULL;
    }
    struct PCB *temp = q->front;
    q->front = q->front->next;
    if(q->front == NULL)
    {
        q->rear = NULL;
    }
    temp->next = NULL;
    return temp;
}

// Remove a process from any queue
void removeProcess(struct Queue *q, struct PCB *p)
{
    struct PCB *current = q->front;
    struct PCB *previous = NULL;
    while(current != NULL)
    {
        if(current == p)
        {
            if(previous == NULL)
            {
                q->front = current->next;
            }
            else
            {
                previous->next = current->next;
            }
            if(q->rear == current)
            {
                q->rear = previous;
            }
            current->next = NULL;
            return;
        }
        previous = current;
        current = current->next;
    }
}

// HashMap functions
int hashFunction(int pid)
{
    return ((pid % SIZE) + SIZE) % SIZE;
}

void insertHash(struct PCB *p)
{
    int index = hashFunction(p->pid);
    p->hashNext = hashMap[index];
    hashMap[index] = p;
}

struct PCB *searchHash(int pid)
{
    int index = hashFunction(pid);
    struct PCB *temp = hashMap[index];
    while(temp != NULL)
    {
        if(temp->pid == pid)
        {
            return temp;
        }
        temp = temp->hashNext;
    }
    return NULL;
}

// Sort kill events
int compareKills(const void *a, const void *b)
{
    struct Kill *x = (struct Kill *)a;
    struct Kill *y = (struct Kill *)b;
    if(x->time < y->time)
    {
        return -1;
    }
    if(x->time > y->time)
    {
        return 1;
    }
    return 0;
}

// Check if all processes are completed
int allFinished()
{
    for(int i = 0; i < n; i++)
    {
        if(processes[i]->completion_time == -1)
        {
            return 0;
        }
    }
    return 1;
}

// Apply kill events at the start of tick time
void applyKills(int time, int *killIndex, struct PCB **running)
{
    while(*killIndex < killCount && kills[*killIndex].time == time)
    {
        int pid = kills[*killIndex].pid;
        struct PCB *p = searchHash(pid);
        if(p != NULL && p->completion_time == -1)
        {
            removeProcess(&ready, p);
            removeProcess(&waiting, p);
            if(*running == p)
            {
                *running = NULL;
            }
            p->killed = 1;
            p->kill_time = time;
            p->completion_time = time;
            strcpy(p->state, "TERMINATED");
            enqueue(&terminated, p);
            printf("[t=%2d] KILL  %s (%d)\n", time, p->name, p->pid);
        }
        (*killIndex)++;
    }
}

// Update parallel i/o operations
void updateIO(int time)
{
    struct PCB *current = waiting.front;
    struct PCB *previous = NULL;
    while(current != NULL)
    {
        struct PCB *next = current->next;
        current->io_remaining--;
        if(current->io_remaining == 0)
        {
            if(previous == NULL)
            {
                waiting.front = next;
            }
            else
            {
                previous->next = next;
            }
            if(waiting.rear == current)
            {
                waiting.rear = previous;
            }
            current->next = NULL;
            strcpy(current->state, "READY");
            enqueue(&ready, current);
            printf("[t=%2d] IO DONE %s (%d) -> READY\n", time + 1, current->name, current->pid);
        }
        else
        {
            previous = current;
        }
        current = next;
    }
}

// Read input
int readInput()
{
    char line[200];
    printf("Enter process details and KILL events:\n");
    printf("Process: name PID burst IO_start IO_duration\n");
    printf("Kill: kill PID time\n");
    printf("Use - or 0 for no I/O.\n");
    printf("Press Enter on an empty line when done.\n\n");
    while(fgets(line, sizeof(line), stdin) != NULL)
    {
        char token[30], a[20], b[20], ioStart[20], ioDuration[20];
        int count = sscanf(line, "%29s %19s %19s %19s %19s", token, a, b, ioStart, ioDuration);
        // Empty line means end of input
        if(count <= 0)
        {
            break;
        }
        // Read kill event
        if(strcasecmp(token, "kill") == 0)
        {
            if(killCount >= SIZE)
            {
                printf("Too many kill events.\n");
                return 0;
            }
            if(count != 3)
            {
                printf("Invalid KILL input.\n");
                return 0;
            }
            kills[killCount].pid = atoi(a);
            kills[killCount].time = atoi(b);
            if(kills[killCount].time < 0)
            {
                printf("Invalid kill time.\n");
                return 0;
            }
            killCount++;
        }
        // Read process details
        else
        {
            if(n >= SIZE)
            {
                printf("Too many processes.\n");
                return 0;
            }
            if(count != 5)
            {
                printf("Invalid process input.\n");
                return 0;
            }
            struct PCB *p = (struct PCB *)malloc(sizeof(struct PCB));
            if(p == NULL)
            {
                printf("Memory allocation failed.\n");
                return 0;
            }
            strcpy(p->name, token);
            p->pid = atoi(a);
            p->burst = atoi(b);
            if(p->burst <= 0)
            {
                free(p);
                printf("CPU burst must be positive.\n");
                return 0;
            }
            p->io_start = atoi(ioStart);
            p->io_duration = atoi(ioDuration);
            if(strcmp(ioStart, "-") == 0 || strcmp(ioDuration, "-") == 0 || p->io_duration <= 0)
            {
                p->io_start = -1;
                p->io_duration = 0;
            }
            if(p->io_duration > 0 && (p->io_start < 1 || p->io_start >= p->burst))
            {
                free(p);
                printf("Invalid I/O start time (must be between 1 and burst-1).\n");
                return 0;
            }
            if(searchHash(p->pid) != NULL)
            {
                free(p);
                printf("Duplicate PID is not allowed.\n");
                return 0;
            }
            p->remaining = p->burst;
            p->io_remaining = p->io_duration;
            p->executed = 0;
            p->io_done = 0;
            p->completion_time = -1;
            p->killed = 0;
            p->kill_time = -1;
            p->order = n;
            strcpy(p->state, "READY");
            p->next = NULL;
            p->hashNext = NULL;
            processes[n++] = p;
            insertHash(p);
            enqueue(&ready, p);
        }
    }
    return 1;
}

// Main scheduler
void simulate()
{
    int time = 0;
    int killIndex = 0;
    struct PCB *running = NULL;
    qsort(kills, killCount, sizeof(struct Kill), compareKills);
    printf("\n--- Timeline ---\n");
    while(!allFinished())
    {
        // Apply kill events
        applyKills(time, &killIndex, &running);
        if(allFinished())
        {
            break;
        }
        // Select process using FCFS
        if(running == NULL)
        {
            while(!isEmpty(&ready))
            {
                running = dequeue(&ready);
                if(running->completion_time == -1)
                {
                    break;
                }
                running = NULL;
            }
        }
        // Log what the CPU is doing in this tick
        if(running != NULL)
        {
            strcpy(running->state, "RUNNING");
            printf("[t=%2d] RUN   %s (%d)  cpu %d/%d\n", time, running->name, running->pid, running->executed + 1, running->burst);
        }
        else
        {
            printf("[t=%2d] IDLE\n", time);
        }
        // Simulate one time unit
        if(USE_SLEEP)
        {
            sleep(1);
        }
        // Execute one CPU tick
        if(running != NULL)
        {
            running->remaining--;
            running->executed++;
        }
        updateIO(time);
        // Check completion or I/O request
        if(running != NULL)
        {
            // Process completed
            if(running->remaining == 0)
            {
                running->completion_time = time + 1;
                strcpy(running->state, "TERMINATED");
                enqueue(&terminated, running);
                printf("[t=%2d] DONE  %s (%d)\n", time + 1, running->name, running->pid);
                running = NULL;
            }
            // Process requests I/O
            else if(running->io_done == 0 && running->io_duration > 0 && running->executed == running->io_start)
            {
                running->io_done = 1;
                strcpy(running->state, "WAITING");
                enqueue(&waiting, running);
                printf("[t=%2d] IO    %s (%d) -> WAITING for %d\n", time + 1, running->name, running->pid, running->io_duration);
                running = NULL;
            }
        }
        time++;
    }
}

// Display final results
void displayResults()
{
    // Remove every process from the Terminated queue, then sort by input order
    struct PCB *done[SIZE];
    int count = 0;
    struct PCB *t;
    while((t = dequeue(&terminated)) != NULL)
    {
        done[count++] = t;
    }
    for(int i = 1; i < count; i++)
    {
        struct PCB *key = done[i];
        int j = i - 1;
        while(j >= 0 && done[j]->order > key->order)
        {
            done[j + 1] = done[j];
            j--;
        }
        done[j + 1] = key;
    }
    printf("\n");
    if(killCount > 0)
    {
        printf("%-8s %-12s %-8s %-8s %-18s %-12s %-10s\n", "PID", "Name", "CPU", "IO", "Status", "Turnaround", "Waiting");
    }
    else
    {
        printf("%-8s %-12s %-8s %-8s %-12s %-10s\n", "PID", "Name", "CPU", "IO", "Turnaround", "Waiting");
    }
    printf("---------------------------------------------------------------------------------\n");
    for(int i = 0; i < count; i++)
    {
        struct PCB *p = done[i];
        if(p->killed)
        {
            char status[30];
            sprintf(status, "KILLED at %d", p->kill_time);
            printf("%-8d %-12s %-8d %-8d %-18s %-12s %-10s\n", p->pid, p->name, p->burst, p->io_duration, status, "-", "-");
        }
        else
        {
            int turnaround = p->completion_time;
            int waitingTime = turnaround - p->burst;
            if(killCount > 0)
            {
                printf("%-8d %-12s %-8d %-8d %-18s %-12d %-10d\n", p->pid, p->name, p->burst, p->io_duration, "OK", turnaround, waitingTime);
            }
            else
            {
                printf("%-8d %-12s %-8d %-8d %-12d %-10d\n", p->pid, p->name, p->burst, p->io_duration, turnaround, waitingTime);
            }
        }
    }
    printf("\n");
}

int main()
{
    initQueue(&ready);
    initQueue(&waiting);
    initQueue(&terminated);
    if(!readInput())
    {
        return 1;
    }
    if(n == 0)
    {
        printf("No processes entered.\n");
        return 0;
    }
    simulate();
    displayResults();
    for(int i = 0; i < n; i++)
    {
        free(processes[i]);
    }
    return 0;
}