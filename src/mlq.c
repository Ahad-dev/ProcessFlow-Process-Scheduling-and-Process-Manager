/**
 * @file mlq.c
 * @brief Multilevel Queue (MLQ) scheduling algorithm
 * 
 * MLQ partitions processes into fixed queues based on their priority.
 * Each queue has its own scheduling algorithm, and queues are scheduled
 * with absolute priority (higher-priority queue must be empty before
 * lower-priority queue runs).
 * 
 * Queue Configuration:
 * - Queue 0 (priority 0-2): System processes, Round Robin with quantum=2
 * - Queue 1 (priority 3-5): Interactive processes, Round Robin with quantum=4
 * - Queue 2 (priority 6+): Batch processes, FCFS
 */

#include "scheduler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MLQ_NUM_QUEUES 3

/* Priority ranges for each queue level */
#define MLQ_QUEUE0_MAX_PRIORITY 2   /* Priority 0-2 -> Queue 0 */
#define MLQ_QUEUE1_MAX_PRIORITY 5   /* Priority 3-5 -> Queue 1 */
/* Priority 6+ -> Queue 2 */

/* Time quantums for each queue */
#define MLQ_QUEUE0_QUANTUM 2
#define MLQ_QUEUE1_QUANTUM 4
/* Queue 2 uses FCFS (no quantum) */

/**
 * @struct MLQLevel
 * @brief Single queue level in MLQ
 */
typedef struct {
    int *queue;      /* Array of process IDs */
    int front;
    int rear;
    int size;
    int capacity;
    int quantum;     /* Time quantum for this queue (0 for FCFS) */
    int use_rr;      /* 1 for Round Robin, 0 for FCFS */
} MLQLevel;

/**
 * @brief Create a queue level
 */
static MLQLevel *mlq_level_create(int capacity, int quantum, int use_rr) {
    MLQLevel *level = (MLQLevel *)malloc(sizeof(MLQLevel));
    if (level == NULL) return NULL;
    
    level->queue = (int *)malloc(capacity * sizeof(int));
    if (level->queue == NULL) {
        free(level);
        return NULL;
    }
    
    level->front = 0;
    level->rear = -1;
    level->size = 0;
    level->capacity = capacity;
    level->quantum = quantum;
    level->use_rr = use_rr;
    
    return level;
}

/**
 * @brief Destroy a queue level
 */
static void mlq_level_destroy(MLQLevel *level) {
    if (level != NULL) {
        if (level->queue != NULL) free(level->queue);
        free(level);
    }
}

/**
 * @brief Check if queue is empty
 */
static int mlq_level_is_empty(MLQLevel *level) {
    return level->size == 0;
}

/**
 * @brief Check if process is in queue
 */
static int mlq_level_contains(MLQLevel *level, int pid) {
    for (int i = 0; i < level->size; i++) {
        int idx = (level->front + i) % level->capacity;
        if (level->queue[idx] == pid) return 1;
    }
    return 0;
}

/**
 * @brief Add process to queue
 */
static void mlq_level_enqueue(MLQLevel *level, int pid) {
    if (level->size >= level->capacity) return;
    if (mlq_level_contains(level, pid)) return;
    
    level->rear = (level->rear + 1) % level->capacity;
    level->queue[level->rear] = pid;
    level->size++;
}

/**
 * @brief Remove and return process from queue
 */
static int mlq_level_dequeue(MLQLevel *level) {
    if (mlq_level_is_empty(level)) return -1;
    
    int pid = level->queue[level->front];
    level->front = (level->front + 1) % level->capacity;
    level->size--;
    
    return pid;
}

/**
 * @brief Determine which queue a process belongs to based on priority
 */
static int mlq_get_queue_level(int priority) {
    if (priority <= MLQ_QUEUE0_MAX_PRIORITY) {
        return 0;  /* System processes */
    } else if (priority <= MLQ_QUEUE1_MAX_PRIORITY) {
        return 1;  /* Interactive processes */
    } else {
        return 2;  /* Batch processes */
    }
}

/**
 * @brief Get queue name for display
 */
static const char *mlq_queue_name(int level) {
    switch (level) {
        case 0: return "System (RR q=2)";
        case 1: return "Interactive (RR q=4)";
        case 2: return "Batch (FCFS)";
        default: return "Unknown";
    }
}

int schedule_mlq(SchedulerContext *ctx) {
    if (ctx == NULL || ctx->pt == NULL) {
        return -1;
    }
    
    int proc_count = pt_count(ctx->pt);
    if (proc_count == 0) {
        return -1;
    }
    
    if (ctx->config.verbose) {
        printf("\nStarting Multilevel Queue (MLQ) scheduling with %d processes...\n", proc_count);
        printf("Queue 0: System processes (priority 0-2), Round Robin, quantum=2\n");
        printf("Queue 1: Interactive processes (priority 3-5), Round Robin, quantum=4\n");
        printf("Queue 2: Batch processes (priority 6+), FCFS\n\n");
    }
    
    /* Create queue levels */
    MLQLevel *queues[MLQ_NUM_QUEUES];
    queues[0] = mlq_level_create(proc_count + 1, MLQ_QUEUE0_QUANTUM, 1);  /* RR */
    queues[1] = mlq_level_create(proc_count + 1, MLQ_QUEUE1_QUANTUM, 1);  /* RR */
    queues[2] = mlq_level_create(proc_count + 1, 0, 0);                    /* FCFS */
    
    if (queues[0] == NULL || queues[1] == NULL || queues[2] == NULL) {
        for (int i = 0; i < MLQ_NUM_QUEUES; i++) {
            if (queues[i] != NULL) mlq_level_destroy(queues[i]);
        }
        return -1;
    }
    
    ctx->current_time = 0;
    int completed = 0;
    
    /* Track which processes have been added to their queues */
    int *in_system = (int *)calloc(proc_count, sizeof(int));
    if (in_system == NULL) {
        for (int i = 0; i < MLQ_NUM_QUEUES; i++) mlq_level_destroy(queues[i]);
        return -1;
    }
    
    /* Add processes that arrive at time 0 to their respective queues */
    for (int i = 0; i < proc_count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p != NULL && p->arrival_time == 0) {
            int level = mlq_get_queue_level(p->priority);
            mlq_level_enqueue(queues[level], p->id);
            in_system[i] = 1;
            
            if (ctx->config.verbose) {
                printf("Time 0: P%d assigned to Queue %d (%s)\n", 
                       p->id, level, mlq_queue_name(level));
            }
        }
    }
    
    while (completed < proc_count) {
        /* Check for new arrivals and add to appropriate queues */
        for (int i = 0; i < proc_count; i++) {
            if (in_system[i]) continue;
            
            Process *p = pt_get_by_index(ctx->pt, i);
            if (p != NULL && p->arrival_time <= ctx->current_time && p->state == READY) {
                int level = mlq_get_queue_level(p->priority);
                mlq_level_enqueue(queues[level], p->id);
                in_system[i] = 1;
                
                if (ctx->config.verbose) {
                    printf("Time %d: P%d arrives, assigned to Queue %d (%s)\n",
                           ctx->current_time, p->id, level, mlq_queue_name(level));
                }
            }
        }
        
        /* Find highest priority non-empty queue */
        int active_queue = -1;
        for (int q = 0; q < MLQ_NUM_QUEUES; q++) {
            if (!mlq_level_is_empty(queues[q])) {
                active_queue = q;
                break;
            }
        }
        
        if (active_queue < 0) {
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
            } else {
                ctx->current_time++;
            }
            continue;
        }
        
        /* Get next process from the active queue */
        int pid = mlq_level_dequeue(queues[active_queue]);
        Process *p = pt_get(ctx->pt, pid);
        
        if (p == NULL || p->state == TERMINATED) {
            continue;
        }
        
        p->state = RUNNING;
        
        if (!p->has_started) {
            p->start_time = ctx->current_time;
            p->has_started = 1;
        }
        
        MLQLevel *current_queue = queues[active_queue];
        int slice_start = ctx->current_time;
        int time_slice;
        
        if (current_queue->use_rr) {
            /* Round Robin: execute for quantum or until completion */
            time_slice = (p->remaining_time < current_queue->quantum) 
                         ? p->remaining_time : current_queue->quantum;
        } else {
            /* FCFS: execute until completion */
            time_slice = p->remaining_time;
        }
        
        if (ctx->config.verbose) {
            printf("Time %d: P%d starts/resumes from Queue %d (remaining=%d, slice=%d)\n",
                   ctx->current_time, p->id, active_queue, p->remaining_time, time_slice);
        }
        
        /* Execute for time slice */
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
                    int level = mlq_get_queue_level(newp->priority);
                    mlq_level_enqueue(queues[level], newp->id);
                    in_system[i] = 1;
                    
                    if (ctx->config.verbose) {
                        printf("Time %d: P%d arrives, assigned to Queue %d\n",
                               ctx->current_time, newp->id, level);
                    }
                }
            }
            
            /* Check for preemption (higher priority queue became non-empty) */
            if (current_queue->use_rr && t < time_slice - 1) {
                int higher_queue_ready = 0;
                for (int q = 0; q < active_queue; q++) {
                    if (!mlq_level_is_empty(queues[q])) {
                        higher_queue_ready = 1;
                        break;
                    }
                }
                
                if (higher_queue_ready && p->remaining_time > 0) {
                    /* Preempt current process */
                    if (ctx->config.verbose) {
                        printf("Time %d: P%d preempted by higher priority queue\n",
                               ctx->current_time, p->id);
                    }
                    scheduler_add_gantt(ctx, p->id, slice_start, ctx->current_time);
                    p->state = READY;
                    mlq_level_enqueue(queues[active_queue], p->id);
                    goto next_iteration;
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
            /* Quantum expired (Round Robin) - move to back of same queue */
            p->state = READY;
            mlq_level_enqueue(queues[active_queue], p->id);
            
            if (ctx->config.verbose) {
                printf("Time %d: P%d quantum expired (remaining=%d)\n",
                       ctx->current_time, p->id, p->remaining_time);
            }
        }
        
        next_iteration:;
    }
    
    /* Cleanup */
    free(in_system);
    for (int i = 0; i < MLQ_NUM_QUEUES; i++) {
        mlq_level_destroy(queues[i]);
    }
    
    if (ctx->config.verbose) {
        printf("\nMultilevel Queue scheduling completed at time %d\n", ctx->current_time);
    }
    
    return 0;
}
