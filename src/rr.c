/**
 * @file rr.c
 * @brief Round Robin scheduling algorithm
 * 
 * Round Robin is a preemptive scheduling algorithm where each process
 * gets a fixed time quantum. After the quantum expires, the process
 * is moved to the back of the ready queue.
 */

#include "scheduler.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* Simple circular queue for Round Robin */
typedef struct {
    int *queue;
    int front;
    int rear;
    int size;
    int capacity;
} RRQueue;

static RRQueue *rr_queue_create(int capacity) {
    RRQueue *q = (RRQueue *)malloc(sizeof(RRQueue));
    if (q == NULL) return NULL;
    
    q->queue = (int *)malloc(capacity * sizeof(int));
    if (q->queue == NULL) {
        free(q);
        return NULL;
    }
    
    q->front = 0;
    q->rear = -1;
    q->size = 0;
    q->capacity = capacity;
    
    return q;
}

static void rr_queue_destroy(RRQueue *q) {
    if (q != NULL) {
        if (q->queue != NULL) free(q->queue);
        free(q);
    }
}

static int rr_queue_is_empty(RRQueue *q) {
    return q->size == 0;
}

static int rr_queue_contains(RRQueue *q, int id) {
    for (int i = 0; i < q->size; i++) {
        int idx = (q->front + i) % q->capacity;
        if (q->queue[idx] == id) return 1;
    }
    return 0;
}

static void rr_queue_enqueue(RRQueue *q, int id) {
    if (q->size >= q->capacity) return;
    if (rr_queue_contains(q, id)) return;  /* Avoid duplicates */
    
    q->rear = (q->rear + 1) % q->capacity;
    q->queue[q->rear] = id;
    q->size++;
}

static int rr_queue_dequeue(RRQueue *q) {
    if (rr_queue_is_empty(q)) return -1;
    
    int id = q->queue[q->front];
    q->front = (q->front + 1) % q->capacity;
    q->size--;
    
    return id;
}

int schedule_rr(SchedulerContext *ctx) {
    if (ctx == NULL || ctx->pt == NULL) {
        return -1;
    }
    
    int proc_count = pt_count(ctx->pt);
    if (proc_count == 0) {
        return -1;
    }
    
    int quantum = ctx->config.time_quantum;
    if (quantum <= 0) {
        quantum = 4;  /* Default quantum */
    }
    
    if (ctx->config.verbose) {
        printf("\nStarting Round Robin scheduling with %d processes, quantum=%d...\n\n",
               proc_count, quantum);
    }
    
    /* Create ready queue */
    RRQueue *ready_queue = rr_queue_create(proc_count + 1);
    if (ready_queue == NULL) {
        return -1;
    }
    
    ctx->current_time = 0;
    int completed = 0;
    
    /* Track which processes have been added to queue */
    int *in_system = (int *)calloc(proc_count, sizeof(int));
    if (in_system == NULL) {
        rr_queue_destroy(ready_queue);
        return -1;
    }
    
    /* Add processes that arrive at time 0 to ready queue */
    for (int i = 0; i < proc_count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p != NULL && p->arrival_time == 0) {
            rr_queue_enqueue(ready_queue, p->id);
            in_system[i] = 1;
        }
    }
    
    while (completed < proc_count) {
        /* Check for new arrivals and add to queue */
        for (int i = 0; i < proc_count; i++) {
            if (in_system[i]) continue;
            
            Process *p = pt_get_by_index(ctx->pt, i);
            if (p != NULL && p->arrival_time <= ctx->current_time && p->state == READY) {
                rr_queue_enqueue(ready_queue, p->id);
                in_system[i] = 1;
            }
        }
        
        if (rr_queue_is_empty(ready_queue)) {
            /* No process ready - find next arrival */
            if (ctx->config.verbose) {
                printf("Time %d: CPU idle\n", ctx->current_time);
            }
            
            int next_arrival = -1;
            for (int i = 0; i < proc_count; i++) {
                Process *proc = pt_get_by_index(ctx->pt, i);
                if (proc != NULL && proc->state == READY) {
                    if (next_arrival < 0 || proc->arrival_time < next_arrival) {
                        next_arrival = proc->arrival_time;
                    }
                }
            }
            
            if (next_arrival > ctx->current_time) {
                scheduler_add_gantt(ctx, 0, ctx->current_time, next_arrival);
                ctx->current_time = next_arrival;
                
                /* Add newly arrived processes */
                for (int i = 0; i < proc_count; i++) {
                    if (in_system[i]) continue;
                    
                    Process *p = pt_get_by_index(ctx->pt, i);
                    if (p != NULL && p->arrival_time <= ctx->current_time) {
                        rr_queue_enqueue(ready_queue, p->id);
                        in_system[i] = 1;
                    }
                }
            } else {
                ctx->current_time++;
            }
            continue;
        }
        
        /* Get next process from queue */
        int pid = rr_queue_dequeue(ready_queue);
        Process *p = pt_get(ctx->pt, pid);
        
        if (p == NULL || p->state == TERMINATED) {
            continue;
        }
        
        p->state = RUNNING;
        
        if (!p->has_started) {
            p->start_time = ctx->current_time;
            p->has_started = 1;
        }
        
        if (ctx->config.verbose) {
            printf("Time %d: P%d starts/resumes (remaining=%d, quantum=%d)\n",
                   ctx->current_time, p->id, p->remaining_time, quantum);
        }
        
        int slice_start = ctx->current_time;
        int time_slice = (p->remaining_time < quantum) ? p->remaining_time : quantum;
        
        /* Execute for time quantum or until completion */
        for (int t = 0; t < time_slice; t++) {
            if (ctx->config.time_unit_ms > 0) {
                usleep(ctx->config.time_unit_ms * 1000);
            }
            
            p->remaining_time--;
            ctx->current_time++;
            
            /* Check for new arrivals during execution */
            for (int i = 0; i < proc_count; i++) {
                if (in_system[i]) continue;
                
                Process *newp = pt_get_by_index(ctx->pt, i);
                if (newp != NULL && newp->arrival_time <= ctx->current_time) {
                    rr_queue_enqueue(ready_queue, newp->id);
                    in_system[i] = 1;
                }
            }
        }
        
        /* Add slice to Gantt chart */
        scheduler_add_gantt(ctx, p->id, slice_start, ctx->current_time);
        
        if (p->remaining_time == 0) {
            /* Process completed */
            p->state = TERMINATED;
            p->completion_time = ctx->current_time;
            completed++;
            
            if (ctx->config.verbose) {
                printf("Time %d: P%d completed\n", ctx->current_time, p->id);
            }
        } else {
            /* Quantum expired - move to back of queue */
            p->state = READY;
            rr_queue_enqueue(ready_queue, p->id);
            
            if (ctx->config.verbose) {
                printf("Time %d: P%d quantum expired (remaining=%d)\n",
                       ctx->current_time, p->id, p->remaining_time);
            }
        }
    }
    
    free(in_system);
    rr_queue_destroy(ready_queue);
    
    if (ctx->config.verbose) {
        printf("\nRound Robin scheduling completed at time %d\n", ctx->current_time);
    }
    
    return 0;
}
