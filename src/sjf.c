/**
 * @file sjf.c
 * @brief Shortest Job First (SJF) scheduling algorithm
 * 
 * Implements both non-preemptive SJF and preemptive SJF (SRTF - 
 * Shortest Remaining Time First).
 * 
 * Non-preemptive: Once a process starts, it runs to completion.
 * Preemptive (SRTF): If a new process arrives with shorter remaining
 * time than the current process, preemption occurs.
 */

#include "scheduler.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/**
 * @brief Find process with shortest burst/remaining time among ready processes
 * 
 * @param ctx Scheduler context
 * @param use_remaining 1 to use remaining_time (preemptive), 0 for burst_time
 */
static Process *sjf_select_next(SchedulerContext *ctx, int use_remaining) {
    Process *selected = NULL;
    int count = pt_count(ctx->pt);
    
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(ctx->pt, i);
        if (p == NULL) continue;
        
        /* Only consider READY processes that have arrived */
        if (p->state != READY && p->state != RUNNING) continue;
        if (p->arrival_time > ctx->current_time) continue;
        if (p->state == TERMINATED) continue;
        
        int time_to_compare = use_remaining ? p->remaining_time : p->burst_time;
        
        if (selected == NULL) {
            selected = p;
        } else {
            int selected_time = use_remaining ? selected->remaining_time : selected->burst_time;
            
            if (time_to_compare < selected_time) {
                selected = p;
            } else if (time_to_compare == selected_time) {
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
 * @brief Non-preemptive SJF scheduling
 */
static int schedule_sjf_nonpreemptive(SchedulerContext *ctx) {
    int proc_count = pt_count(ctx->pt);
    int completed = 0;
    ctx->current_time = 0;
    
    if (ctx->config.verbose) {
        printf("\nStarting SJF (Non-Preemptive) scheduling with %d processes...\n\n", proc_count);
    }
    
    while (completed < proc_count) {
        /* Select process with shortest burst among arrived processes */
        Process *p = sjf_select_next(ctx, 0);  /* Use burst_time */
        
        if (p == NULL) {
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
        
        /* Mark as running */
        p->state = RUNNING;
        
        if (!p->has_started) {
            p->start_time = ctx->current_time;
            p->has_started = 1;
        }
        
        if (ctx->config.verbose) {
            printf("Time %d: P%d starts (burst=%d)\n", 
                   ctx->current_time, p->id, p->burst_time);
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
 * @brief Preemptive SJF (SRTF) scheduling
 */
static int schedule_sjf_preemptive(SchedulerContext *ctx) {
    int proc_count = pt_count(ctx->pt);
    int completed = 0;
    ctx->current_time = 0;
    Process *current_process = NULL;
    int slice_start = 0;
    
    if (ctx->config.verbose) {
        printf("\nStarting SJF (Preemptive/SRTF) scheduling with %d processes...\n\n", proc_count);
    }
    
    while (completed < proc_count) {
        /* Select process with shortest remaining time */
        Process *p = sjf_select_next(ctx, 1);  /* Use remaining_time */
        
        if (p == NULL) {
            /* Record current process slice before idle */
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
        
        /* Check for context switch (preemption) */
        if (current_process != p) {
            /* Record previous process slice */
            if (current_process != NULL && slice_start < ctx->current_time) {
                scheduler_add_gantt(ctx, current_process->id, slice_start, ctx->current_time);
                
                if (current_process->remaining_time > 0) {
                    current_process->state = READY;  /* Preempted */
                    if (ctx->config.verbose) {
                        printf("Time %d: P%d preempted (remaining=%d)\n",
                               ctx->current_time, current_process->id, current_process->remaining_time);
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
                printf("Time %d: P%d starts/resumes (remaining=%d)\n",
                       ctx->current_time, p->id, p->remaining_time);
            }
        }
        
        /* Execute one time unit */
        if (ctx->config.time_unit_ms > 0) {
            usleep(ctx->config.time_unit_ms * 1000);
        }
        p->remaining_time--;
        ctx->current_time++;
        
        /* Check if process completed */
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

int schedule_sjf(SchedulerContext *ctx, int preemptive) {
    if (ctx == NULL || ctx->pt == NULL) {
        return -1;
    }
    
    if (pt_count(ctx->pt) == 0) {
        return -1;
    }
    
    if (preemptive) {
        return schedule_sjf_preemptive(ctx);
    } else {
        return schedule_sjf_nonpreemptive(ctx);
    }
}
