/**
 * @file process.c
 * @brief Process management implementation
 */

#include "process.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Track allocations for metrics */
static size_t total_process_allocations = 0;
static size_t total_process_bytes = 0;

Process *process_create(int id, int arrival, int burst, int priority) {
    /* Validate input parameters */
    if (!process_validate(arrival, burst, priority)) {
        fprintf(stderr, "Error: Invalid process parameters (arrival=%d, burst=%d, priority=%d)\n",
                arrival, burst, priority);
        return NULL;
    }
    
    Process *p = (Process *)malloc(sizeof(Process));
    if (p == NULL) {
        perror("Failed to allocate process");
        return NULL;
    }
    
    /* Track allocation */
    total_process_allocations++;
    total_process_bytes += sizeof(Process);
    
    /* Initialize process fields */
    p->id = id;
    p->pid = 0;                     /* 0 indicates simulated process */
    p->arrival_time = arrival;
    p->burst_time = burst;
    p->remaining_time = burst;      /* Initially full burst remaining */
    p->priority = priority;
    p->state = READY;
    p->start_time = -1;             /* -1 indicates not yet started */
    p->completion_time = -1;
    p->waiting_time = 0;
    p->thread = 0;
    p->run_sem = NULL;
    p->has_started = 0;
    
    return p;
}

void process_free(Process *p) {
    if (p == NULL) {
        return;
    }
    
    /* Clean up semaphore if created */
    if (p->run_sem != NULL) {
        /* Named semaphore needs special handling */
        char sem_name[64];
        snprintf(sem_name, sizeof(sem_name), "/proc_sem_%d", p->id);
        sem_close(p->run_sem);
        sem_unlink(sem_name);
    }
    
    free(p);
}

const char *process_state_str(proc_state_t state) {
    switch (state) {
        case READY:      return "READY";
        case RUNNING:    return "RUNNING";
        case WAITING:    return "WAITING";
        case TERMINATED: return "TERMINATED";
        default:         return "UNKNOWN";
    }
}

void process_copy(Process *dest, const Process *src) {
    if (dest == NULL || src == NULL) {
        return;
    }
    
    dest->id = src->id;
    dest->pid = src->pid;
    dest->arrival_time = src->arrival_time;
    dest->burst_time = src->burst_time;
    dest->remaining_time = src->remaining_time;
    dest->priority = src->priority;
    dest->state = src->state;
    dest->start_time = src->start_time;
    dest->completion_time = src->completion_time;
    dest->waiting_time = src->waiting_time;
    dest->has_started = src->has_started;
    /* Note: thread and semaphore are not copied - they are process-specific */
    dest->thread = 0;
    dest->run_sem = NULL;
}

int process_validate(int arrival, int burst, int priority) {
    /* Arrival time must be non-negative */
    if (arrival < 0) {
        return 0;
    }
    
    /* Burst time must be positive */
    if (burst <= 0) {
        return 0;
    }
    
    /* Priority must be non-negative */
    if (priority < 0) {
        return 0;
    }
    
    return 1;
}

/* Utility functions for memory tracking */
size_t process_get_total_allocations(void) {
    return total_process_allocations;
}

size_t process_get_total_bytes(void) {
    return total_process_bytes;
}
