#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sched.h>
#define MAX_PROCESSES 10

struct Process {
    int id;
    int arrival_time;
    int burst_time;
    int io_time;
    int second_burst_time;
    int remaining_time;
};

struct Process processes[MAX_PROCESSES];
int num_processes;
int time_quantum;
int current_time = 0;
int queue[MAX_PROCESSES];
int ready_queue[MAX_PROCESSES];
int front = -1, rear = -1;
int ready_front = -1, ready_rear = -1;
int visited[MAX_PROCESSES];

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void enqueue(int process_id) {
    if (rear == MAX_PROCESSES - 1) {
        return;
    }
    if (front == -1)
        front = 0;
    rear++;
    queue[rear] = process_id;
}

int dequeue() {
    if (front == -1 || front > rear) {
        return -1;
    }
    int process_id = queue[front];
    front++;
    return process_id;
}

void enqueue_ready(int process_id) {
    if (ready_rear == MAX_PROCESSES - 1) {
        return;
    }
    if (ready_front == -1)
        ready_front = 0;
    ready_rear++;
    ready_queue[ready_rear] = process_id;
}

int dequeue_ready() {
    if (ready_front == -1 || ready_front > ready_rear) {
        return -1;
    }
    int process_id = ready_queue[ready_front];
    ready_front++;
    return process_id;
}

void *schedule_processes(void *arg) {
    while (1) {
        pthread_mutex_lock(&mutex);
        int process_id = dequeue();
        pthread_mutex_unlock(&mutex);

        if (process_id == -1) {
            int all_completed = 1;
            for (int i = 0; i < num_processes; i++) {
                if (processes[i].remaining_time > 0) {
                    all_completed = 0;
                    break;
                }
            }
            if (all_completed)
                break;
            else
                continue;
        }

        int time_given = (processes[process_id].remaining_time < time_quantum) ? processes[process_id].remaining_time : time_quantum;
        current_time += time_given;
        processes[process_id].remaining_time -= time_given;

        for (int i = 0; i < time_given; i++) {
            printf("P%d ", process_id + 1);
            fflush(stdout);
        }

        for (int i = 0; i < num_processes; i++) {
            if (processes[i].arrival_time <= current_time && processes[i].remaining_time > 0 && visited[i] == 0) {
                pthread_mutex_lock(&mutex);
                enqueue(i);
                visited[i] = 1;
                pthread_mutex_unlock(&mutex);
            }
        }

        if (processes[process_id].remaining_time > 0) {
            pthread_mutex_lock(&mutex);
            enqueue(process_id);
            pthread_mutex_unlock(&mutex);
        }
    }
    pthread_exit(NULL);
}
void *io_handler(void *arg) {
    while (1) {
        pthread_mutex_lock(&mutex);
        int completed_io_process = -1;
        for (int i = 0; i < num_processes; i++) {
            if (processes[i].io_time > 0 && processes[i].arrival_time <= current_time && visited[i] == 1) {
                processes[i].io_time--;
                if (processes[i].io_time == 0) {
                    completed_io_process = i;
                    break;
                }
            }
        }
        pthread_mutex_unlock(&mutex);

        if (completed_io_process != -1) {
            pthread_mutex_lock(&mutex);
            enqueue_ready(completed_io_process); // Enqueue into ready queue
            pthread_mutex_unlock(&mutex);
        }

        int all_completed = 1;
        for (int i = 0; i < num_processes; i++) {
            if (processes[i].remaining_time > 0 || processes[i].io_time > 0) {
                all_completed = 0;
                break;
            }
        }
        if (all_completed)
            break;
    }
    pthread_exit(NULL);
}

void *second_burst_handler(void *arg) {
    while (1) {
        pthread_mutex_lock(&mutex);
        int process_id = dequeue_ready();
        pthread_mutex_unlock(&mutex);

        if (process_id == -1)
            break;

        int time_given = processes[process_id].second_burst_time;
        current_time += time_given;

        for (int i = 0; i < time_given; i++) {
            printf("P%d ", process_id + 1);
        }

        processes[process_id].remaining_time -= time_given;

        int all_completed = 1;
        for (int i = 0; i < num_processes; i++) {
            if (processes[i].second_burst_time > 0) {
                all_completed = 0;
                break;
            }
        }
        if (all_completed)
            break;
    }
    pthread_exit(NULL);
}

int compare_arrival_time(const void *a, const void *b) {
    const struct Process *processA = (const struct Process *)a;
    const struct Process *processB = (const struct Process *)b;
    return processA->arrival_time - processB->arrival_time;
}

int main() {
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);

    printf("Enter the number of processes: ");
    scanf("%d", &num_processes);

    printf("Enter the time quantum: ");
    scanf("%d", &time_quantum);

    printf("Enter arrival time, burst time, I/O time, and second burst time for each process:\n");
    for (int i = 0; i < num_processes; i++) {
        processes[i].id = i;
        visited[i] = 0;
        printf("Process %d:\n", i + 1);
        printf("Arrival time: ");
        scanf("%d", &processes[i].arrival_time);
        printf("Burst time: ");
        scanf("%d", &processes[i].burst_time);
        printf("I/O time: ");
        scanf("%d", &processes[i].io_time);
        printf("Second burst time: ");
        scanf("%d", &processes[i].second_burst_time);
        processes[i].remaining_time = processes[i].burst_time;
    }

    qsort(processes, num_processes, sizeof(struct Process), compare_arrival_time);

    enqueue(processes[0].id);
    visited[processes[0].id] = 1;

    pthread_t scheduler_thread, io_thread, second_burst_thread;
    pthread_create(&scheduler_thread, &attr, schedule_processes, NULL);
    pthread_create(&io_thread, &attr, io_handler, NULL);
    pthread_create(&second_burst_thread, &attr, second_burst_handler, NULL);
    pthread_join(scheduler_thread, NULL);
    pthread_join(io_thread, NULL);
    pthread_join(second_burst_thread, NULL);

    pthread_attr_destroy(&attr);

    printf("\n");

    return 0;
}

---------------------------------------------------------------------------------------------------------
[user02@fedora shell]$ gedit pp22d.c
[user02@fedora shell]$ gcc -lpthread pp22d.c -o pp22d
[user02@fedora shell]$ ./pp22d
Enter the number of processes: 3
Enter the time quantum: 3
Enter arrival time, burst time, I/O time, and second burst time for each process:
Process 1:
Arrival time: 0
Burst time: 6
I/O time: 10
Second burst time: 4
Process 2:
Arrival time: 2
Burst time: 9
I/O time: 15
Second burst time: 6
Process 3:
Arrival time: 4
Burst time: 3
I/O time: 5
Second burst time: 2
P1 P1 P1 P2 P2 P2 P1 P1 P1 P3 P3 P3 P2 P2 P2 P2 P2 P2 P3 P3 P1 P1 P1 P1 P2 P2 P2 P2 P2 P2 
[user02@fedora shell]$ gedit pp22d.c
[user02@fedora shell]$ 

-------------------------------------------------------------------------------------------------
[user02@fedora shell]$ ./pp22d
Enter the number of processes: 5
Enter the time quantum: 2
Enter arrival time, burst time, I/O time, and second burst time for each process:
Process 1:
Arrival time: 0
Burst time: 5
I/O time: 0
Second burst time: 0
Process 2:
Arrival time: 1
Burst time: 3
I/O time: 0
Second burst time: 0
Process 3:
Arrival time: 2
Burst time: 1
I/O time: 0
Second burst time: 0
Process 4:
Arrival time: 3
Burst time: 2
I/O time: 0
Second burst time: 0
Process 5:
Arrival time: 4
Burst time: 3
I/O time: 0
Second burst time: 0
P1 P1 P2 P2 P3 P1 P1 P4 P4 P5 P5 P2 P1 P5 
[user02@fedora shell]$ 

----------------------------------------------------------------------------
