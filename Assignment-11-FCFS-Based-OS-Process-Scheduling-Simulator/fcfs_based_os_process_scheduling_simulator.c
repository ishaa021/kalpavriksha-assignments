#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>

#define TABLE_SIZE 1009
#define MAX_PROCESSES 10000
#define MAX_KILL_EVENTS 10000

int system_time = 0;
int process_count = 0;

typedef enum
{
    READY,
    RUNNING,
    WAITING,
    TERMINATED
} ProcessState;

struct Process
{
    int pid;
    char name[100];

    int burst_time;
    int remaining_time;
    int io_start_time;
    int io_duration;
    int io_remaining_time;
    int completion_time;
    int waiting_time;
    int executed_time;
    int io_completed;
    ProcessState state;
    int killed;

    struct Process *next;
};

struct Queue
{
    struct Process *front;
    struct Process *rear;
};

struct HashNode
{
    int pid;
    struct Process *process;
    struct HashNode *next;
};

struct HashMap
{
    struct HashNode *table[TABLE_SIZE];
};

struct KillEvent
{
    int pid;
    int kill_time;
    int applied;
};

int parseInt(char str[], int *value)
{
    char *end;
    long num;

    errno = 0;
    num = strtol(str, &end, 10);

    if (str == end || *end != '\0' ||
        errno == ERANGE ||
        num < INT_MIN || num > INT_MAX)
    {
        return 0;
    }

    *value = (int)num;
    return 1;
}


void clearInputBuffer()
{
    int ch;

    while ((ch = getchar()) != '\n' && ch != EOF);
}

void initializeQueue(struct Queue *q)
{
    q->front = NULL;
    q->rear = NULL;
}

int isEmpty(struct Queue *q)
{
    return q->front == NULL;
}

void enqueue(struct Queue *q, struct Process *p)
{
    p->next = NULL;

    if (isEmpty(q))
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

struct Process* dequeue(struct Queue *q)
{
    if (isEmpty(q))
    {
        return NULL;
    }

    struct Process *temp = q->front;
    q->front = q->front->next;

    if (q->front == NULL)
    {
        q->rear = NULL;
    }

    temp->next = NULL;
    return temp;
}

void removeFromQueue(struct Queue *q, struct Process *p)
{
    struct Process *temp = q->front;
    struct Process *prev = NULL;

    while (temp != NULL)
    {
        if (temp == p)
        {
            if (prev == NULL)
            {
                q->front = temp->next;
            }
            else
            {
                prev->next = temp->next;
            }

            if (temp == q->rear)
            {
                q->rear = prev;
            }

            temp->next = NULL;
            return;
        }

        prev = temp;
        temp = temp->next;
    }
}

void initializeHashMap(struct HashMap *map)
{
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        map->table[i] = NULL;
    }
}

int hashFunction(int pid)
{
    return pid % TABLE_SIZE;
}

struct Process* searchProcess(struct HashMap *map, int pid)
{
    int index = hashFunction(pid);
    struct HashNode *temp = map->table[index];

    while (temp != NULL)
    {
        if (temp->pid == pid)
        {
            return temp->process;
        }
        temp = temp->next;
    }
    return NULL;
}

int insertProcess(struct HashMap *map, struct Process *p)
{
    int index = hashFunction(p->pid);

    struct HashNode *newNode =(struct HashNode*)malloc(sizeof(struct HashNode));

    if (newNode == NULL)
    {
        printf("Memory allocation failed!\n");
        return 0;
    }

    newNode->pid = p->pid;
    newNode->process = p;
    newNode->next = map->table[index];
    map->table[index] = newNode;
    return 1;
}

void removeFromHashMap(struct HashMap *map, int pid)
{
    int index = hashFunction(pid);
    struct HashNode *temp = map->table[index];
    struct HashNode *prev = NULL;

    while (temp != NULL)
    {
        if (temp->pid == pid)
        {
            if (prev == NULL)
            {
                map->table[index] = temp->next;
            }
            else
            {
                prev->next = temp->next;
            }

            free(temp);
            return;
        }

        prev = temp;
        temp = temp->next;
    }
}

void createProcess(struct HashMap *map, struct Queue *readyQueue, char name[], int pid, int burst, int io_start, int io_duration)
{
    if (searchProcess(map, pid) != NULL)
    {
        printf("Process with PID %d already exists!\n", pid);
        return;
    }

    struct Process *newProcess =
        (struct Process*)malloc(sizeof(struct Process));

    if (newProcess == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    newProcess->pid = pid;
    strcpy(newProcess->name, name);
    newProcess->burst_time = burst;
    newProcess->remaining_time = burst;
    newProcess->executed_time = 0;
    newProcess->io_start_time = io_start;
    newProcess->io_duration = io_duration;
    newProcess->io_remaining_time = io_duration;
    newProcess->completion_time = -1;
    newProcess->waiting_time = 0;
    newProcess->io_completed = (io_start == -1);
    newProcess->state = READY;
    newProcess->killed = 0;
    newProcess->next = NULL;

    if (!insertProcess(map, newProcess))
    {
        free(newProcess);
        return;
    }
    enqueue(readyQueue, newProcess);
    process_count++;
    printf("Process %s (PID: %d) created successfully!\n",
           name, pid);
}

int inputProcesses( struct HashMap *map, struct Queue *readyQueue)
{
    char input[20];
    int n;

    printf("Enter number of processes: ");

    while (1)
    {
        if (scanf("%19s", input) != 1)
        {
            printf("Input error!\n");
            return 0;
        }

        if (parseInt(input, &n) &&
            n > 0 && n <= MAX_PROCESSES)
        {
            break;
        }

        printf("Invalid number of processes! Enter again: ");
    }

    clearInputBuffer();

    for (int i = 0; i < n; i++)
    {
        char name[100];
        char pidInput[20];
        char burstInput[20];
        char io_start[20];
        char io_duration[20];

        int pid, burst;
        int start = -1;
        int duration = 0;

        printf("\nEnter process details:\n");

        int result = scanf("%99s %19s %19s %19s %19s", name, pidInput, burstInput, io_start, io_duration);

        if (result != 5)
        {
            printf("Invalid input! Please enter all five fields.\n");
            clearInputBuffer();
            i--;
            continue;
        }

        clearInputBuffer();

        if (!parseInt(pidInput, &pid) || !parseInt(burstInput, &burst))
        {
            printf("Invalid PID or burst time!\n");
            i--;
            continue;
        }

        if (strcmp(io_start, "-") != 0)
        {
            if (!parseInt(io_start, &start) || !parseInt(io_duration, &duration))
            {
                printf("Invalid I/O values!\n");
                i--;
                continue;
            }
        }
        else
        {
            if (!parseInt(io_duration, &duration))
            {
                printf("Invalid I/O duration!\n");
                i--;
                continue;
            }
        }

        if (pid <= 0 || burst <= 0 || start < -1 || start >= burst || duration < 0 || (start == -1 && duration != 0) || (start >= 0 && duration <= 0))
        {
            printf("Invalid process details!\n");
            i--;
            continue;
        }

        createProcess(map, readyQueue, name, pid, burst,  start, duration);
    }

    return 1;
}

void moveToWaiting(struct Queue *waitingQueue, struct Process *p)
{
    p->state = WAITING;
    enqueue(waitingQueue, p);
    printf("Time %d: Process %s moved to Waiting Queue\n", system_time, p->name);
}

void updateIO(struct Queue *waitingQueue, struct Queue *readyQueue)
{
    struct Process *temp = waitingQueue->front;
    struct Process *prev = NULL;

    while (temp != NULL)
    {
        temp->io_remaining_time--;

        if (temp->io_remaining_time == 0)
        {
            struct Process *completed = temp;

            if (prev == NULL)
            {
                waitingQueue->front = temp->next;
            }
            else
            {
                prev->next = temp->next;
            }

            if (temp == waitingQueue->rear)
            {
                waitingQueue->rear = prev;
            }

            temp = temp->next;

            completed->io_completed = 1;
            completed->state = READY;

            enqueue(readyQueue, completed);

            printf("Time %d: I/O completed for %s\n", system_time, completed->name);
        }
        else
        {
            prev = temp;
            temp = temp->next;
        }
    }
}

void updateWaitingTime(struct Queue *readyQueue)
{
    struct Process *temp = readyQueue->front;
    while (temp != NULL)
    {
        temp->waiting_time++;
        temp = temp->next;
    }
}

void terminateProcess( struct Process *p, struct Queue *terminatedQueue)
{
    p->state = TERMINATED;
    p->completion_time = system_time;

    enqueue(terminatedQueue, p);

    printf("Time %d: Process %s completed execution\n", system_time, p->name);
}

void applyKillEvents(struct KillEvent events[], int killCount, struct HashMap *map, struct Queue *readyQueue, struct Queue *waitingQueue, struct Queue *terminatedQueue, struct Process **running)
{
    for (int i = 0; i < killCount; i++)
    {
        if (events[i].applied == 0 &&
            events[i].kill_time == system_time)
        {
            events[i].applied = 1;

            struct Process *p = searchProcess(map, events[i].pid);

            if (p == NULL || p->state == TERMINATED)
            {
                continue;
            }

            if (*running == p)
            {
                *running = NULL;
            }
            else if (p->state == READY)
            {
                removeFromQueue(readyQueue, p);
            }
            else if (p->state == WAITING)
            {
                removeFromQueue(waitingQueue, p);
            }

            p->state = TERMINATED;
            p->killed = 1;
            p->completion_time = system_time;

            enqueue(terminatedQueue, p);

            printf("\nTime %d: Process %s (PID: %d) KILLED\n", system_time, p->name, p->pid);
        }
    }
}

void executeProcess( struct Process *p, struct Queue *readyQueue, struct Queue *waitingQueue, struct Queue *terminatedQueue)
{
    p->state = RUNNING;

    printf("Time %d: Executing %s (PID: %d)\n", system_time, p->name, p->pid);

    p->remaining_time--;
    p->executed_time++;

    system_time++;

    updateIO(waitingQueue, readyQueue);

    if (p->remaining_time == 0)
    {
        terminateProcess(p, terminatedQueue);
    }
    else if (p->io_completed == 0 && p->executed_time == p->io_start_time)
    {
        moveToWaiting(waitingQueue, p);
    }

    sleep(1);
}

void scheduler( struct Queue *readyQueue, struct Queue *waitingQueue, struct Queue *terminatedQueue, struct HashMap *map, struct KillEvent events[], int killCount)
{
    struct Process *running = NULL;

    while (1)
    {
        int terminatedCount = 0;

        struct Process *check = terminatedQueue->front;

        while (check != NULL)
        {
            terminatedCount++;
            check = check->next;
        }

        if (terminatedCount == process_count)
        {
            break;
        }

        applyKillEvents(events, killCount, map, readyQueue, waitingQueue, terminatedQueue, &running);

        while (running == NULL && !isEmpty(readyQueue))
        {
            struct Process *p = dequeue(readyQueue);

            if (p->io_completed == 0 && p->executed_time == p->io_start_time)
            {
                moveToWaiting(waitingQueue, p);
                continue;
            }

            running = p;
            running->state = RUNNING;

            printf("\nTime %d: Selected %s (PID: %d)\n", system_time, running->name, running->pid);
        }

        if (running == NULL)
        {
            if (isEmpty(waitingQueue))
            {
                break;
            }

            printf("Time %d: CPU Idle\n", system_time);

            system_time++;

            updateIO(waitingQueue, readyQueue);

            sleep(1);
            continue;
        }

        updateWaitingTime(readyQueue);
        executeProcess(running, readyQueue, waitingQueue, terminatedQueue);

        if (running->state == TERMINATED || running->state == WAITING)
        {
            running = NULL;
        }
    }
}

void displayResults(struct Queue *terminatedQueue)
{
    printf("\n\n");
    printf("============== FINAL RESULTS ==============\n\n");

    printf("%-8s %-15s %-8s %-8s %-15s %-12s %-12s\n", "PID", "Name", "CPU", "IO", "Status", "Turnaround", "Waiting");

    struct Process *temp = terminatedQueue->front;

    while (temp != NULL)
    {
        if (temp->killed)
        {
            printf("%-8d %-15s %-8d %-8d KILLED at %-7d %-12s %-12s\n", temp->pid, temp->name, temp->burst_time, temp->io_duration, temp->completion_time, "-", "-");
        }
        else
        {
            int turnaround = temp->completion_time;

            printf("%-8d %-15s %-8d %-8d %-15s %-12d %-12d\n", temp->pid, temp->name, temp->burst_time, temp->io_duration, "OK", turnaround, temp->waiting_time);
        }

        temp = temp->next;
    }

    printf("\n============================================\n");
}

void destroyHashMap(struct HashMap *map)
{
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        struct HashNode *temp = map->table[i];

        while (temp != NULL)
        {
            struct HashNode *next = temp->next;

            free(temp);
            temp = next;
        }

        map->table[i] = NULL;
    }
}

void freeProcessQueue(struct Queue *queue)
{
    struct Process *temp = queue->front;

    while (temp != NULL)
    {
        struct Process *next = temp->next;

        free(temp);
        temp = next;
    }

    queue->front = NULL;
    queue->rear = NULL;
}

void freeTerminatedProcesses(struct Queue *terminatedQueue)
{
    freeProcessQueue(terminatedQueue);
}

int main()
{
    struct Queue readyQueue;
    struct Queue waitingQueue;
    struct Queue terminatedQueue;

    struct HashMap processMap;
    struct KillEvent *events = NULL;
    
    initializeQueue(&readyQueue);
    initializeQueue(&waitingQueue);
    initializeQueue(&terminatedQueue);

    initializeHashMap(&processMap);
    
    if (!inputProcesses(&processMap, &readyQueue))
    {
        goto cleanup;
    }

    int killCount;
    char killCountInput[20];

    printf("\nEnter number of kill events: ");

    if (scanf("%19s", killCountInput) != 1 || !parseInt(killCountInput, &killCount) || killCount < 0 || killCount > MAX_KILL_EVENTS)
    {
        printf("Invalid kill event count!\n");
        goto cleanup;
    }

    clearInputBuffer();

    if (killCount > 0)
    {
        events = (struct KillEvent*)malloc((size_t)killCount * sizeof(struct KillEvent));

        if (events == NULL)
        {
            printf("Memory allocation failed!\n");
            goto cleanup;
        }

        for (int i = 0; i < killCount; i++)
        {
            char command[20];
            char pidInput[20];
            char killTimeInput[20];

            printf("Enter kill event (KILL PID kill_time): ");

            int result = scanf("%19s %19s %19s", command, pidInput, killTimeInput );

            if (result != 3)
            {
                printf("Invalid kill event input!\n");
                clearInputBuffer();
                i--;
                continue;
            }

            clearInputBuffer();

            if (strcmp(command, "KILL") != 0)
            {
                printf("Invalid command! Use KILL.\n");
                i--;
                continue;
            }

            if (!parseInt(pidInput, &events[i].pid) ||
                !parseInt(killTimeInput, &events[i].kill_time))
            {
                printf("Invalid PID or kill time!\n");
                i--;
                continue;
            }

            if (events[i].pid <= 0 ||
                events[i].kill_time < 0)
            {
                printf("PID must be positive and kill time cannot be negative!\n");
                i--;
                continue;
            }

            if (searchProcess(&processMap, events[i].pid) == NULL)
            {
                printf("Invalid PID! Process does not exist.\n");
                i--;
                continue;
            }

            events[i].applied = 0;
        }
    }

    scheduler(&readyQueue, &waitingQueue, &terminatedQueue, &processMap, events, killCount);

    displayResults(&terminatedQueue);
    free(events);
    goto cleanup_success;
    cleanup:
    free(events);
    cleanup_success:
    destroyHashMap(&processMap);
    freeProcessQueue(&readyQueue);
    freeProcessQueue(&waitingQueue);
    freeTerminatedProcesses(&terminatedQueue);

    return 0;
}