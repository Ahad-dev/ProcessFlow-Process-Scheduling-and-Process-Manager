/**
 * @file priority.c
 * @brief Priority scheduling algorithm
 * 
 * Implements both non-preemptive and preemptive priority scheduling.
 * Lower priority value = higher priority (0 is highest).
 * 
 * Non-preemptive: Process runs to completion once started.
 * Preemptive: Higher priority process can preempt running process.
 */

#include "scheduler.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/**
 * @brief Find process with highest priority (lowest value) among ready processes
 */
static Process *priority_select_next(SchedulerContext *ctx) {
    Process *selected = NULL;
    int count = pt_count(ctx->pt);
    
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p == NULL) continue;
        
        /* Only consider ready/running processes that have arrived */
        if (p->state == TERMINATED) continue;
        if (p->arrival_time > ctx->current_time) continue;
        if (p->remaining_time <= 0) continue;
        
        if (selected == NULL) {
            selected = p;
        } else {
            /* Lower priority value = higher priority */
            if (p->priority < selected->priority) {
                selected = p;
            } else if (p->priority == selected->priority) {
                /* Tie-breaker: earlier arrival, then lower ID */
                if (p->arrival_time < selected->arrival_time) {
                    selected = p;
                } else if (p->arrival_time == selected->arrival_time && p->id < selected->id) {
                    selected = p;
                }
            }
        }
    }
    
    return selected;
}

/**
 * @brief Non-preemptive priority scheduling
 */
static int schedule_priority_nonpreemptive(SchedulerContext *ctx) {
    int proc_count = pt_count(ctx->pt);
    int completed = 0;
    ctx->current_time = 0;
    
    if (ctx->config.verbose) {
        printf("\nStarting Priority (Non-Preemptive) scheduling with %d processes...\n", proc_count);
        printf("Note: Lower priority value = Higher priority\n\n");
    }
    
    while (completed < proc_count) {
        Process *p = priority_select_next(ctx);
        
        if (p == NULL) {
            if (ctx->config.verbose) {
                printf("Time %d: CPU idle\n", ctx->current_time);
            }
            
            /* Find next arrival */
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
        
        p->state = RUNNING;
        
        if (!p->has_started) {
            p->start_time = ctx->current_time;
            p->has_started = 1;
        }
        
        if (ctx->config.verbose) {
            printf("Time %d: P%d starts (priority=%d, burst=%d)\n",
                   ctx->current_time, p->id, p->priority, p->burst_time);
        }
        
        int start_time = ctx->current_time;
        
        /* Execute to completion */
        while (p->remaining_time > 0) {
            if (ctx->config.time_unit_ms > 0) {
                usleep(ctx->config.time_unit_ms * 1000);
            }
            p->remaining_time--;
            ctx->current_time++;
        }
        
        p->state = TERMINATED;
        p->completion_time = ctx->current_time;
        completed++;
        
        scheduler_add_gantt(ctx, p->id, start_time, ctx->current_time);
        
        if (ctx->config.verbose) {
            printf("Time %d: P%d completed\n", ctx->current_time, p->id);
        }
    }
    
    return 0;
}

/**
 * @brief Preemptive priority scheduling
 */
static int schedule_priority_preemptive(SchedulerContext *ctx) {
    int proc_count = pt_count(ctx->pt);
    int completed = 0;
    ctx->current_time = 0;
    Process *current_process = NULL;
    int slice_start = 0;
    
    if (ctx->config.verbose) {
        printf("\nStarting Priority (Preemptive) scheduling with %d processes...\n", proc_count);
        printf("Note: Lower priority value = Higher priority\n\n");
    }
    
    while (completed < proc_count) {
        Process *p = priority_select_next(ctx);
        
        if (p == NULL) {
            /* Record current slice before idle */
            if (current_process != NULL) {
                scheduler_add_gantt(ctx, current_process->id, slice_start, ctx->current_time);
                current_process = NULL;
            }
            
            if (ctx->config.verbose) {
                printf("Time %d: CPU idle\n", ctx->current_time);
            }
            
            /* Find next arrival */
            int next_arrival = -1;
            for (int i = 0; i < proc_count; i++) {
                Process *proc = pt_get_by_index(ctx->pt, i);
                if (proc != NULL && proc->state == READY && proc->remaining_time > 0) {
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
        
        /* Check for context switch */
        if (current_process != p) {
            /* Record previous process slice */
            if (current_process != NULL && slice_start < ctx->current_time) {
                scheduler_add_gantt(ctx, current_process->id, slice_start, ctx->current_time);
                
                if (current_process->remaining_time > 0) {
                    current_process->state = READY;
                    if (ctx->config.verbose) {
                        printf("Time %d: P%d preempted by P%d (higher priority %d < %d)\n",
                               ctx->current_time, current_process->id, p->id,
                               p->priority, current_process->priority);
                    }
                }
            }
            
            current_process = p;
            slice_start = ctx->current_time;
            
            if (!p->has_started) {
                p->start_time = ctx->current_time;
                p->has_started = 1;
            }
            
            p->state = RUNNING;
            
            if (ctx->config.verbose) {
                printf("Time %d: P%d starts/resumes (priority=%d, remaining=%d)\n",
                       ctx->current_time, p->id, p->priority, p->remaining_time);
            }
        }
        
        /* Execute one time unit */
        if (ctx->config.time_unit_ms > 0) {
            usleep(ctx->config.time_unit_ms * 1000);
        }
        p->remaining_time--;
        ctx->current_time++;
        
        /* Check if completed */
        if (p->remaining_time == 0) {
            p->state = TERMINATED;
            p->completion_time = ctx->current_time;
            completed++;
            
            scheduler_add_gantt(ctx, p->id, slice_start, ctx->current_time);
            
            if (ctx->config.verbose) {
                printf("Time %d: P%d completed\n", ctx->current_time, p->id);
            }
            
            current_process = NULL;
        }
    }
    
    return 0;
}

int schedule_priority(SchedulerContext *ctx, int preemptive) {
    if (ctx == NULL || ctx->pt == NULL) {
        return -1;
    }
    
    if (pt_count(ctx->pt) == 0) {
        return -1;
    }
    
    if (preemptive) {
        return schedule_priority_preemptive(ctx);
    } else {
        return schedule_priority_nonpreemptive(ctx);
    }
}
