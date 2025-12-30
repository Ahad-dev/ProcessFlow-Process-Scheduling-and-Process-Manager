/**
 * @file scheduler.c
 * @brief Main scheduler orchestration and common helpers
 */

#include "scheduler.h"
#include "ipc.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

SchedulerConfig scheduler_default_config(void) {
    SchedulerConfig config;
    config.time_quantum = 4;
    config.mode = MODE_SIMULATION;
    config.verbose = 1;
    config.time_unit_ms = 100;  /* 100ms per time unit */
    config.mlq_queues = 3;      /* 3 queue levels for MLQ/MLFQ */
    config.mlfq_boost_interval = 20;  /* Boost all processes every 20 time units */
    return config;
}

SchedulerContext *scheduler_create(ProcessTable *pt, SchedulerConfig config) {
    if (pt == NULL) {
        return NULL;
    }
    
    SchedulerContext *ctx = (SchedulerContext *)malloc(sizeof(SchedulerContext));
    if (ctx == NULL) {
        perror("Failed to allocate scheduler context");
        return NULL;
    }
    
    ctx->pt = pt;
    ctx->config = config;
    ctx->current_time = 0;
    ctx->running_process = NULL;
    
    /* Initialize metrics */
    int proc_count = pt_count(pt);
    if (proc_count > 0) {
        ctx->metrics.process_metrics = (ProcessMetrics *)calloc(proc_count, sizeof(ProcessMetrics));
        ctx->metrics.process_count = proc_count;
    } else {
        ctx->metrics.process_metrics = NULL;
        ctx->metrics.process_count = 0;
    }
    
    /* Initialize Gantt chart */
    ctx->gantt_capacity = 100;
    ctx->gantt = gantt_create(ctx->gantt_capacity);
    ctx->gantt_count = 0;
    
    /* Initialize synchronization primitives */
    pthread_mutex_init(&ctx->sched_mutex, NULL);
    pthread_cond_init(&ctx->sched_cond, NULL);
    ctx->scheduler_running = 0;
    
    return ctx;
}

void scheduler_destroy(SchedulerContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    pthread_mutex_destroy(&ctx->sched_mutex);
    pthread_cond_destroy(&ctx->sched_cond);
    
    if (ctx->metrics.process_metrics != NULL) {
        free(ctx->metrics.process_metrics);
    }
    
    if (ctx->gantt != NULL) {
        gantt_destroy(ctx->gantt);
    }
    
    free(ctx);
}

const char *scheduler_algorithm_name(scheduling_algorithm_t alg) {
    switch (alg) {
        case ALG_FCFS:       return "First Come First Serve (FCFS)";
        case ALG_SJF_NP:     return "Shortest Job First (Non-Preemptive)";
        case ALG_SJF_P:      return "Shortest Job First (Preemptive - SRTF)";
        case ALG_PRIORITY_NP: return "Priority Scheduling (Non-Preemptive)";
        case ALG_PRIORITY_P:  return "Priority Scheduling (Preemptive)";
        case ALG_RR:         return "Round Robin";
        case ALG_MLQ:        return "Multilevel Queue (MLQ)";
        case ALG_MLFQ:       return "Multilevel Feedback Queue (MLFQ)";
        default:               return "Unknown Algorithm";
    }
}

int scheduler_run(SchedulerContext *ctx, scheduling_algorithm_t alg) {
    if (ctx == NULL || ctx->pt == NULL) {
        return -1;
    }
    
    int proc_count = pt_count(ctx->pt);
    if (proc_count == 0) {
        printf("No processes to schedule!\n");
        return -1;
    }
    
    /* Reset process table for fresh run */
    pt_reset(ctx->pt);
    
    /* Reset context state */
    ctx->current_time = 0;
    ctx->running_process = NULL;
    ctx->gantt_count = 0;
    
    /* Reallocate metrics if needed */
    if (ctx->metrics.process_metrics != NULL) {
        free(ctx->metrics.process_metrics);
    }
    ctx->metrics.process_metrics = (ProcessMetrics *)calloc(proc_count, sizeof(ProcessMetrics));
    ctx->metrics.process_count = proc_count;
    
    printf("\n========================================\n");
    printf("Running: %s\n", scheduler_algorithm_name(alg));
    printf("========================================\n");
    
    /* Run appropriate algorithm */
    int result = 0;
    switch (alg) {
        case ALG_FCFS:
            result = schedule_fcfs(ctx);
            break;
        case ALG_SJF_NP:
            result = schedule_sjf(ctx, 0);
            break;
        case ALG_SJF_P:
            result = schedule_sjf(ctx, 1);
            break;
        case ALG_PRIORITY_NP:
            result = schedule_priority(ctx, 0);
            break;
        case ALG_PRIORITY_P:
            result = schedule_priority(ctx, 1);
            break;
        case ALG_RR:
            result = schedule_rr(ctx);
            break;
        case ALG_MLQ:
            result = schedule_mlq(ctx);
            break;
        case ALG_MLFQ:
            result = schedule_mlfq(ctx);
            break;
        default:
            printf("Unknown algorithm!\n");
            return -1;
    }
    
    if (result == 0) {
        /* Collect metrics from processes */
        for (int i = 0; i < proc_count; i++) {
            Process *p = pt_get_by_index(ctx->pt, i);
            if (p != NULL) {
                metrics_record_process(&ctx->metrics, p, i);
            }
        }
        
        /* Calculate aggregate metrics */
        metrics_calculate_aggregates(&ctx->metrics, ctx->current_time);
        
        /* Print results */
        gantt_print(ctx->gantt, ctx->gantt_count);
        metrics_print_process_table(&ctx->metrics);
        metrics_print_report(&ctx->metrics, scheduler_algorithm_name(alg));
    }
    
    return result;
}

void scheduler_add_gantt(SchedulerContext *ctx, int pid, int start, int end) {
    if (ctx == NULL) {
        return;
    }
    
    ctx->gantt = gantt_add(ctx->gantt, &ctx->gantt_count, &ctx->gantt_capacity,
                          pid, start, end);
}

void scheduler_tick(SchedulerContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    /* Simulate one time unit - sleep if in simulation mode */
    if (ctx->config.mode == MODE_SIMULATION && ctx->config.time_unit_ms > 0) {
        usleep(ctx->config.time_unit_ms * 1000);
    }
    
    ctx->current_time++;
}

int scheduler_all_done(SchedulerContext *ctx) {
    if (ctx == NULL || ctx->pt == NULL) {
        return 1;
    }
    
    int count = pt_count(ctx->pt);
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p != NULL && p->state != TERMINATED) {
            return 0;
        }
    }
    
    return 1;
}

int scheduler_ready_count(SchedulerContext *ctx) {
    if (ctx == NULL || ctx->pt == NULL) {
        return 0;
    }
    
    int ready = 0;
    int count = pt_count(ctx->pt);
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p != NULL && p->state == READY && p->arrival_time <= ctx->current_time) {
            ready++;
        }
    }
    
    return ready;
}

/* Comparison functions for sorting */
static int compare_by_arrival(const void *a, const void *b) {
    Process *pa = *(Process **)a;
    Process *pb = *(Process **)b;
    return pa->arrival_time - pb->arrival_time;
}

void scheduler_sort_by_arrival(Process **procs, int count) {
    qsort(procs, count, sizeof(Process *), compare_by_arrival);
}

/* Helper: Get next process that has arrived and is ready */
Process *scheduler_get_next_arrived(SchedulerContext *ctx) {
    if (ctx == NULL || ctx->pt == NULL) {
        return NULL;
    }
    
    int count = pt_count(ctx->pt);
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p != NULL && p->state == READY && p->arrival_time <= ctx->current_time) {
            return p;
        }
    }
    
    return NULL;
}

/* Helper: Get earliest arrival time among non-terminated processes */
int scheduler_get_earliest_arrival(SchedulerContext *ctx) {
    if (ctx == NULL || ctx->pt == NULL) {
        return -1;
    }
    
    int earliest = -1;
    int count = pt_count(ctx->pt);
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p != NULL && p->state != TERMINATED) {
            if (earliest < 0 || p->arrival_time < earliest) {
                earliest = p->arrival_time;
            }
        }
    }
    
    return earliest;
}
