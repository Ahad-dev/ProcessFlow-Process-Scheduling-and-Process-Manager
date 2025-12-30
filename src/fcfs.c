/**
 * @file fcfs.c
 * @brief First Come First Serve (FCFS) scheduling algorithm
 * 
 * FCFS is a non-preemptive scheduling algorithm that executes
 * processes in the order they arrive. Once a process starts
 * execution, it runs to completion.
 */

#include "scheduler.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/**
 * @brief Find next process to run in FCFS order
 * 
 * Selects the process with earliest arrival time among
 * READY processes that have arrived.
 */
static Process *fcfs_select_next(SchedulerContext *ctx) {
    Process *selected = NULL;
    int count = pt_count(ctx->pt);
    
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p != NULL && p->state == READY && p->arrival_time <= ctx->current_time) {
            if (selected == NULL || p->arrival_time < selected->arrival_time) {
                selected = p;
            } else if (p->arrival_time == selected->arrival_time && p->id < selected->id) {
                /* Tie-breaker: lower ID wins */
                selected = p;
            }
        }
    }
    
    return selected;
}

int schedule_fcfs(SchedulerContext *ctx) {
    if (ctx == NULL || ctx->pt == NULL) {
        return -1;
    }
    
    int proc_count = pt_count(ctx->pt);
    if (proc_count == 0) {
        return -1;
    }
    
    if (ctx->config.verbose) {
        printf("\nStarting FCFS scheduling with %d processes...\n\n", proc_count);
    }
    
    int completed = 0;
    ctx->current_time = 0;
    
    while (completed < proc_count) {
        /* Select next process */
        Process *p = fcfs_select_next(ctx);
        
        if (p == NULL) {
            /* No process ready - CPU idle, advance time */
            if (ctx->config.verbose) {
                printf("Time %d: CPU idle\n", ctx->current_time);
            }
            
            /* Find next arrival time to jump to */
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
                /* Add idle time to Gantt chart */
                scheduler_add_gantt(ctx, 0, ctx->current_time, next_arrival);
                ctx->current_time = next_arrival;
            } else {
                ctx->current_time++;
            }
            continue;
        }
        
        /* Mark process as running */
        p->state = RUNNING;
        
        /* Record start time if first execution */
        if (!p->has_started) {
            p->start_time = ctx->current_time;
            p->has_started = 1;
        }
        
        if (ctx->config.verbose) {
            printf("Time %d: P%d starts (burst=%d)\n", 
                   ctx->current_time, p->id, p->burst_time);
        }
        
        int start_time = ctx->current_time;
        
        /* Execute process to completion (non-preemptive) */
        while (p->remaining_time > 0) {
            /* Simulate CPU tick */
            if (ctx->config.time_unit_ms > 0) {
                usleep(ctx->config.time_unit_ms * 1000);
            }
            
            p->remaining_time--;
            ctx->current_time++;
        }
        
        /* Process completed */
        p->state = TERMINATED;
        p->completion_time = ctx->current_time;
        completed++;
        
        /* Add to Gantt chart */
        scheduler_add_gantt(ctx, p->id, start_time, ctx->current_time);
        
        if (ctx->config.verbose) {
            printf("Time %d: P%d completed (turnaround=%d)\n",
                   ctx->current_time, p->id, 
                   p->completion_time - p->arrival_time);
        }
    }
    
    if (ctx->config.verbose) {
        printf("\nFCFS scheduling completed at time %d\n", ctx->current_time);
    }
    
    return 0;
}
