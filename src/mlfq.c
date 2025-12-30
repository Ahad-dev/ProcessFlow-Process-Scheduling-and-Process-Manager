/**
 * @file mlfq.c
 * @brief Multilevel Feedback Queue (MLFQ) scheduling algorithm
 * 
 * MLFQ allows dynamic movement between queues based on process behavior.
 * CPU-bound processes gradually sink to lower queues, while I/O-bound
 * processes stay in higher queues.
 * 
 * Queue Configuration:
 * - Queue 0: Highest priority, Time Quantum = 2
 * - Queue 1: Medium priority, Time Quantum = 4
 * - Queue 2: Lowest priority, Time Quantum = 8
 * 
 * Rules:
 * 1. All new processes start in Queue 0
 * 2. If a process uses its entire quantum, it moves down one queue
 * 3. If a process yields before quantum expires, it stays in same queue
 * 4. Periodic priority boost: All processes return to Queue 0 (prevents starvation)
 */

#include "scheduler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MLFQ_NUM_QUEUES 3

/* Time quantums for each queue level */
#define MLFQ_QUEUE0_QUANTUM 2
#define MLFQ_QUEUE1_QUANTUM 4
#define MLFQ_QUEUE2_QUANTUM 8

/**
 * @struct MLFQLevel
 * @brief Single queue level in MLFQ
 */
typedef struct {
    int *queue;      /* Array of process IDs */
    int front;
    int rear;
    int size;
    int capacity;
    int quantum;     /* Time quantum for this queue */
    int level;       /* Queue level (0-2) */
} MLFQLevel;

/**
 * @struct ProcessQueueInfo
 * @brief Tracks which queue each process is currently in
 */
typedef struct {
    int current_level;    /* Current queue level (0-2) */
    int quantum_used;     /* Quantum used in current burst */
} ProcessQueueInfo;

/**
 * @brief Create a queue level
 */
static MLFQLevel *mlfq_level_create(int capacity, int quantum, int level) {
    MLFQLevel *q = (MLFQLevel *)malloc(sizeof(MLFQLevel));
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
    q->quantum = quantum;
    q->level = level;
    
    return q;
}

/**
 * @brief Destroy a queue level
 */
static void mlfq_level_destroy(MLFQLevel *q) {
    if (q != NULL) {
        if (q->queue != NULL) free(q->queue);
        free(q);
    }
}

/**
 * @brief Check if queue is empty
 */
static int mlfq_level_is_empty(MLFQLevel *q) {
    return q->size == 0;
}

/**
 * @brief Check if process is in queue
 */
static int mlfq_level_contains(MLFQLevel *q, int pid) {
    for (int i = 0; i < q->size; i++) {
        int idx = (q->front + i) % q->capacity;
        if (q->queue[idx] == pid) return 1;
    }
    return 0;
}

/**
 * @brief Add process to queue
 */
static void mlfq_level_enqueue(MLFQLevel *q, int pid) {
    if (q->size >= q->capacity) return;
    if (mlfq_level_contains(q, pid)) return;
    
    q->rear = (q->rear + 1) % q->capacity;
    q->queue[q->rear] = pid;
    q->size++;
}

/**
 * @brief Remove and return process from queue
 */
static int mlfq_level_dequeue(MLFQLevel *q) {
    if (mlfq_level_is_empty(q)) return -1;
    
    int pid = q->queue[q->front];
    q->front = (q->front + 1) % q->capacity;
    q->size--;
    
    return pid;
}

/**
 * @brief Clear all processes from a queue
 */
static void mlfq_level_clear(MLFQLevel *q) {
    q->front = 0;
    q->rear = -1;
    q->size = 0;
}

/**
 * @brief Perform priority boost - move all processes to Queue 0
 */
static void mlfq_priority_boost(MLFQLevel *queues[], ProcessQueueInfo *info, 
                                 SchedulerContext *ctx, int proc_count) {
    if (ctx->config.verbose) {
        printf("Time %d: === PRIORITY BOOST === All processes moved to Queue 0\n",
               ctx->current_time);
    }
    
    /* Clear lower queues and move all non-terminated processes to Queue 0 */
    for (int i = 1; i < MLFQ_NUM_QUEUES; i++) {
        mlfq_level_clear(queues[i]);
    }
    
    /* Also clear Queue 0 and rebuild it */
    mlfq_level_clear(queues[0]);
    
    /* Add all ready/running processes to Queue 0 */
    for (int i = 0; i < proc_count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p != NULL && p->state != TERMINATED && p->remaining_time > 0) {
            mlfq_level_enqueue(queues[0], p->id);
            info[i].current_level = 0;
            info[i].quantum_used = 0;
        }
    }
}

int schedule_mlfq(SchedulerContext *ctx) {
    if (ctx == NULL || ctx->pt == NULL) {
        return -1;
    }
    
    int proc_count = pt_count(ctx->pt);
    if (proc_count == 0) {
        return -1;
    }
    
    int boost_interval = ctx->config.mlfq_boost_interval;
    if (boost_interval <= 0) {
        boost_interval = 20;  /* Default */
    }
    
    if (ctx->config.verbose) {
        printf("\nStarting Multilevel Feedback Queue (MLFQ) scheduling with %d processes...\n", 
               proc_count);
        printf("Queue 0: Highest priority, quantum=%d\n", MLFQ_QUEUE0_QUANTUM);
        printf("Queue 1: Medium priority, quantum=%d\n", MLFQ_QUEUE1_QUANTUM);
        printf("Queue 2: Lowest priority, quantum=%d\n", MLFQ_QUEUE2_QUANTUM);
        printf("Priority boost interval: %d time units\n\n", boost_interval);
    }
    
    /* Create queue levels */
    MLFQLevel *queues[MLFQ_NUM_QUEUES];
    queues[0] = mlfq_level_create(proc_count + 1, MLFQ_QUEUE0_QUANTUM, 0);
    queues[1] = mlfq_level_create(proc_count + 1, MLFQ_QUEUE1_QUANTUM, 1);
    queues[2] = mlfq_level_create(proc_count + 1, MLFQ_QUEUE2_QUANTUM, 2);
    
    if (queues[0] == NULL || queues[1] == NULL || queues[2] == NULL) {
        for (int i = 0; i < MLFQ_NUM_QUEUES; i++) {
            if (queues[i] != NULL) mlfq_level_destroy(queues[i]);
        }
        return -1;
    }
    
    /* Track queue info for each process */
    ProcessQueueInfo *proc_info = (ProcessQueueInfo *)calloc(proc_count, sizeof(ProcessQueueInfo));
    if (proc_info == NULL) {
        for (int i = 0; i < MLFQ_NUM_QUEUES; i++) mlfq_level_destroy(queues[i]);
        return -1;
    }
    
    /* Initialize all processes to Queue 0 */
    for (int i = 0; i < proc_count; i++) {
        proc_info[i].current_level = 0;
        proc_info[i].quantum_used = 0;
    }
    
    ctx->current_time = 0;
    int completed = 0;
    int last_boost_time = 0;
    
    /* Track which processes have been added to the system */
    int *in_system = (int *)calloc(proc_count, sizeof(int));
    if (in_system == NULL) {
        free(proc_info);
        for (int i = 0; i < MLFQ_NUM_QUEUES; i++) mlfq_level_destroy(queues[i]);
        return -1;
    }
    
    /* Add processes that arrive at time 0 to Queue 0 */
    for (int i = 0; i < proc_count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p != NULL && p->arrival_time == 0) {
            mlfq_level_enqueue(queues[0], p->id);
            in_system[i] = 1;
            
            if (ctx->config.verbose) {
                printf("Time 0: P%d enters Queue 0 (new process)\n", p->id);
            }
        }
    }
    
    while (completed < proc_count) {
        /* Check for priority boost */
        if (ctx->current_time - last_boost_time >= boost_interval && ctx->current_time > 0) {
            mlfq_priority_boost(queues, proc_info, ctx, proc_count);
            last_boost_time = ctx->current_time;
        }
        
        /* Check for new arrivals and add to Queue 0 */
        for (int i = 0; i < proc_count; i++) {
            if (in_system[i]) continue;
            
            Process *p = pt_get_by_index(ctx->pt, i);
            if (p != NULL && p->arrival_time <= ctx->current_time && p->state == READY) {
                mlfq_level_enqueue(queues[0], p->id);
                in_system[i] = 1;
                proc_info[i].current_level = 0;
                proc_info[i].quantum_used = 0;
                
                if (ctx->config.verbose) {
                    printf("Time %d: P%d arrives, enters Queue 0\n",
                           ctx->current_time, p->id);
                }
            }
        }
        
        /* Find highest priority non-empty queue */
        int active_queue = -1;
        for (int q = 0; q < MLFQ_NUM_QUEUES; q++) {
            if (!mlfq_level_is_empty(queues[q])) {
                active_queue = q;
                break;
            }
        }
        
        if (active_queue < 0) {
            /* No process ready - find next arrival or boost */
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
            } else {
                ctx->current_time++;
            }
            continue;
        }
        
        /* Get next process from the active queue */
        int pid = mlfq_level_dequeue(queues[active_queue]);
        Process *p = pt_get(ctx->pt, pid);
        
        if (p == NULL || p->state == TERMINATED) {
            continue;
        }
        
        /* Find process index */
        int proc_idx = -1;
        for (int i = 0; i < proc_count; i++) {
            Process *tmp = pt_get_by_index(ctx->pt, i);
            if (tmp != NULL && tmp->id == pid) {
                proc_idx = i;
                break;
            }
        }
        
        if (proc_idx < 0) continue;
        
        p->state = RUNNING;
        
        if (!p->has_started) {
            p->start_time = ctx->current_time;
            p->has_started = 1;
        }
        
        MLFQLevel *current_queue = queues[active_queue];
        int slice_start = ctx->current_time;
        int quantum = current_queue->quantum;
        int time_slice = (p->remaining_time < quantum) ? p->remaining_time : quantum;
        
        if (ctx->config.verbose) {
            printf("Time %d: P%d starts/resumes from Queue %d (remaining=%d, quantum=%d)\n",
                   ctx->current_time, p->id, active_queue, p->remaining_time, quantum);
        }
        
        int used_full_quantum = 1;
        
        /* Execute for time slice */
        for (int t = 0; t < time_slice; t++) {
            if (ctx->config.time_unit_ms > 0) {
                usleep(ctx->config.time_unit_ms * 1000);
            }
            
            p->remaining_time--;
            ctx->current_time++;
            proc_info[proc_idx].quantum_used++;
            
            /* Check for new arrivals during execution */
            for (int i = 0; i < proc_count; i++) {
                if (in_system[i]) continue;
                
                Process *newp = pt_get_by_index(ctx->pt, i);
                if (newp != NULL && newp->arrival_time <= ctx->current_time) {
                    mlfq_level_enqueue(queues[0], newp->id);
                    in_system[i] = 1;
                    proc_info[i].current_level = 0;
                    
                    if (ctx->config.verbose) {
                        printf("Time %d: P%d arrives, enters Queue 0\n",
                               ctx->current_time, newp->id);
                    }
                }
            }
            
            /* Check for priority boost */
            if (ctx->current_time - last_boost_time >= boost_interval) {
                /* Complete current slice first, then boost */
                if (p->remaining_time > 0) {
                    scheduler_add_gantt(ctx, p->id, slice_start, ctx->current_time);
                    p->state = READY;
                    
                    mlfq_priority_boost(queues, proc_info, ctx, proc_count);
                    last_boost_time = ctx->current_time;
                    
                    goto next_iteration;
                }
            }
            
            /* Process completed mid-quantum */
            if (p->remaining_time == 0) {
                used_full_quantum = 0;
                break;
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
                printf("Time %d: P%d completed (was in Queue %d)\n", 
                       ctx->current_time, p->id, active_queue);
            }
        } else if (used_full_quantum) {
            /* Used full quantum - demote to lower queue */
            int new_level = active_queue + 1;
            if (new_level >= MLFQ_NUM_QUEUES) {
                new_level = MLFQ_NUM_QUEUES - 1;  /* Stay in lowest queue */
            }
            
            proc_info[proc_idx].current_level = new_level;
            proc_info[proc_idx].quantum_used = 0;
            p->state = READY;
            mlfq_level_enqueue(queues[new_level], p->id);
            
            if (ctx->config.verbose) {
                if (new_level > active_queue) {
                    printf("Time %d: P%d used full quantum, demoted to Queue %d (remaining=%d)\n",
                           ctx->current_time, p->id, new_level, p->remaining_time);
                } else {
                    printf("Time %d: P%d quantum expired, stays in Queue %d (remaining=%d)\n",
                           ctx->current_time, p->id, new_level, p->remaining_time);
                }
            }
        } else {
            /* Did not use full quantum - stay in same queue */
            proc_info[proc_idx].quantum_used = 0;
            p->state = READY;
            mlfq_level_enqueue(queues[active_queue], p->id);
            
            if (ctx->config.verbose) {
                printf("Time %d: P%d yielded early, stays in Queue %d\n",
                       ctx->current_time, p->id, active_queue);
            }
        }
        
        next_iteration:;
    }
    
    /* Cleanup */
    free(in_system);
    free(proc_info);
    for (int i = 0; i < MLFQ_NUM_QUEUES; i++) {
        mlfq_level_destroy(queues[i]);
    }
    
    if (ctx->config.verbose) {
        printf("\nMultilevel Feedback Queue scheduling completed at time %d\n", ctx->current_time);
    }
    
    return 0;
}
