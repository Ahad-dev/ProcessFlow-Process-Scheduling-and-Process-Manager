/**
 * @file process_table.c
 * @brief Process Table implementation with shared memory support
 */

#include "process_table.h"
#include "ipc.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

/* Named semaphore for cross-process synchronization */
static sem_t *pt_global_sem = NULL;

ProcessTable *pt_create(size_t capacity, int use_shared) {
    ProcessTable *pt = NULL;
    
    if (capacity == 0 || capacity > MAX_PROCESSES) {
        capacity = MAX_PROCESSES;
    }
    
    if (use_shared) {
        /* Create shared memory for process table */
        int fd = ipc_init_shared(PT_SHM_NAME, sizeof(ProcessTable));
        if (fd < 0) {
            fprintf(stderr, "Failed to create shared memory for process table\n");
            return NULL;
        }
        
        /* Map shared memory */
        pt = (ProcessTable *)mmap(NULL, sizeof(ProcessTable),
                                  PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);
        
        if (pt == MAP_FAILED) {
            perror("Failed to map shared memory");
            ipc_unlink_shared(PT_SHM_NAME);
            return NULL;
        }
        
        /* Create named semaphore for cross-process synchronization */
        pt_global_sem = ipc_sem_create(PT_SEM_NAME, 1);
        if (pt_global_sem == SEM_FAILED) {
            fprintf(stderr, "Failed to create semaphore for process table\n");
            munmap(pt, sizeof(ProcessTable));
            ipc_unlink_shared(PT_SHM_NAME);
            return NULL;
        }
        
        pt->is_shared = 1;
    } else {
        /* Regular heap allocation */
        pt = (ProcessTable *)malloc(sizeof(ProcessTable));
        if (pt == NULL) {
            perror("Failed to allocate process table");
            return NULL;
        }
        pt->is_shared = 0;
    }
    
    /* Initialize fields */
    pt->count = 0;
    pt->capacity = capacity;
    pt->next_id = 1;
    
    /* Initialize mutex with shared attribute if using shared memory */
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    if (use_shared) {
        /* PTHREAD_PROCESS_SHARED allows mutex to work across processes */
        pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    }
    pthread_mutex_init(&pt->mutex, &attr);
    pthread_mutexattr_destroy(&attr);
    
    /* Zero out process array */
    memset(pt->processes, 0, sizeof(pt->processes));
    
    return pt;
}

int pt_add(ProcessTable *pt, Process *p) {
    if (pt == NULL || p == NULL) {
        return -1;
    }
    
    pt_lock(pt);
    
    if ((size_t)pt->count >= pt->capacity) {
        pt_unlock(pt);
        fprintf(stderr, "Process table is full (capacity=%zu)\n", pt->capacity);
        return -1;
    }
    
    /* Assign ID if not already set */
    if (p->id <= 0) {
        p->id = pt->next_id++;
    } else if (p->id >= pt->next_id) {
        pt->next_id = p->id + 1;
    }
    
    /* Copy process data to table */
    process_copy(&pt->processes[pt->count], p);
    pt->count++;
    
    int assigned_id = p->id;
    pt_unlock(pt);
    
    return assigned_id;
}

Process *pt_get(ProcessTable *pt, int id) {
    if (pt == NULL || id <= 0) {
        return NULL;
    }
    
    pt_lock(pt);
    
    for (int i = 0; i < pt->count; i++) {
        if (pt->processes[i].id == id) {
            pt_unlock(pt);
            return &pt->processes[i];
        }
    }
    
    pt_unlock(pt);
    return NULL;
}

Process *pt_get_by_index(ProcessTable *pt, int index) {
    if (pt == NULL || index < 0 || index >= pt->count) {
        return NULL;
    }
    
    return &pt->processes[index];
}

int pt_update(ProcessTable *pt, Process *p) {
    if (pt == NULL || p == NULL) {
        return -1;
    }
    
    pt_lock(pt);
    
    for (int i = 0; i < pt->count; i++) {
        if (pt->processes[i].id == p->id) {
            /* Preserve thread and semaphore from original */
            pthread_t orig_thread = pt->processes[i].thread;
            sem_t *orig_sem = pt->processes[i].run_sem;
            
            process_copy(&pt->processes[i], p);
            
            pt->processes[i].thread = orig_thread;
            pt->processes[i].run_sem = orig_sem;
            
            pt_unlock(pt);
            return 0;
        }
    }
    
    pt_unlock(pt);
    return -1;
}

int pt_remove(ProcessTable *pt, int id) {
    if (pt == NULL || id <= 0) {
        return -1;
    }
    
    pt_lock(pt);
    
    for (int i = 0; i < pt->count; i++) {
        if (pt->processes[i].id == id) {
            /* Shift remaining processes */
            for (int j = i; j < pt->count - 1; j++) {
                process_copy(&pt->processes[j], &pt->processes[j + 1]);
            }
            pt->count--;
            pt_unlock(pt);
            return 0;
        }
    }
    
    pt_unlock(pt);
    return -1;
}

int pt_count(ProcessTable *pt) {
    if (pt == NULL) {
        return 0;
    }
    return pt->count;
}

void pt_reset(ProcessTable *pt) {
    if (pt == NULL) {
        return;
    }
    
    pt_lock(pt);
    
    for (int i = 0; i < pt->count; i++) {
        pt->processes[i].state = READY;
        pt->processes[i].remaining_time = pt->processes[i].burst_time;
        pt->processes[i].start_time = -1;
        pt->processes[i].completion_time = -1;
        pt->processes[i].waiting_time = 0;
        pt->processes[i].has_started = 0;
    }
    
    pt_unlock(pt);
}

void pt_destroy(ProcessTable *pt) {
    if (pt == NULL) {
        return;
    }
    
    pthread_mutex_destroy(&pt->mutex);
    
    if (pt->is_shared) {
        /* Unmap and unlink shared memory */
        munmap(pt, sizeof(ProcessTable));
        ipc_unlink_shared(PT_SHM_NAME);
        
        /* Clean up semaphore */
        if (pt_global_sem != NULL) {
            ipc_sem_close(pt_global_sem);
            ipc_sem_unlink(PT_SEM_NAME);
            pt_global_sem = NULL;
        }
    } else {
        free(pt);
    }
}

void pt_lock(ProcessTable *pt) {
    if (pt == NULL) {
        return;
    }
    
    /* Use named semaphore for shared memory, mutex otherwise */
    if (pt->is_shared && pt_global_sem != NULL) {
        ipc_sem_wait(pt_global_sem);
    }
    pthread_mutex_lock(&pt->mutex);
}

void pt_unlock(ProcessTable *pt) {
    if (pt == NULL) {
        return;
    }
    
    pthread_mutex_unlock(&pt->mutex);
    if (pt->is_shared && pt_global_sem != NULL) {
        ipc_sem_post(pt_global_sem);
    }
}

void pt_print(ProcessTable *pt) {
    if (pt == NULL) {
        printf("Process table is NULL\n");
        return;
    }
    
    pt_lock(pt);
    
    printf("\n");
    printf("+-----+----------+-------+----------+--------+-----------+------------+\n");
    printf("| ID  | Arrival  | Burst | Priority | Remain | State     | Completion |\n");
    printf("+-----+----------+-------+----------+--------+-----------+------------+\n");
    
    if (pt->count == 0) {
        printf("|              No processes in table                                 |\n");
    } else {
        for (int i = 0; i < pt->count; i++) {
            Process *p = &pt->processes[i];
            printf("| P%-2d |    %3d   |  %3d  |    %3d   |   %3d  | %-9s |    %3d     |\n",
                   p->id, p->arrival_time, p->burst_time, p->priority,
                   p->remaining_time, process_state_str(p->state),
                   p->completion_time >= 0 ? p->completion_time : 0);
        }
    }
    
    printf("+-----+----------+-------+----------+--------+-----------+------------+\n");
    printf("Total processes: %d / %zu\n", pt->count, pt->capacity);
    
    pt_unlock(pt);
}
