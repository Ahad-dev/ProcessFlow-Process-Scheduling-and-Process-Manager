/**
 * @file process_table.h
 * @brief Process Table with POSIX Shared Memory support
 * 
 * Implements a process table that can be stored in POSIX shared memory,
 * allowing forked child processes and parent to share process information.
 * 
 * Thread safety is ensured via pthread_mutex for in-process access and
 * POSIX named semaphores for cross-process synchronization.
 */

#ifndef PROCESS_TABLE_H
#define PROCESS_TABLE_H

#include "process.h"
#include <pthread.h>
#include <semaphore.h>
#include <stddef.h>

#define PT_SHM_NAME "/cpu_scheduler_pt"
#define PT_SEM_NAME "/cpu_scheduler_sem"
#define MAX_PROCESSES 100

/**
 * @struct ProcessTable
 * @brief Container for process entries with synchronization primitives
 */
typedef struct ProcessTable {
    Process processes[MAX_PROCESSES]; /* Array of process entries */
    int count;                        /* Current number of processes */
    size_t capacity;                  /* Maximum capacity */
    pthread_mutex_t mutex;            /* In-process mutex for thread safety */
    int next_id;                      /* Next available process ID */
    int is_shared;                    /* Flag: 1 if in shared memory */
} ProcessTable;

/**
 * @brief Create a new process table
 * 
 * Allocates and initializes a process table. Can be created in
 * regular heap memory or POSIX shared memory based on use_shared flag.
 * 
 * @param capacity Maximum number of processes
 * @param use_shared 1 to use shared memory, 0 for heap allocation
 * @return Pointer to ProcessTable, NULL on failure
 */
ProcessTable *pt_create(size_t capacity, int use_shared);

/**
 * @brief Add a process to the table
 * 
 * Copies the process data into the table. Thread-safe operation.
 * 
 * @param pt Process table pointer
 * @param p Process to add
 * @return Process ID on success, -1 on failure
 */
int pt_add(ProcessTable *pt, Process *p);

/**
 * @brief Get a process by ID
 * 
 * Returns a pointer to the process entry in the table.
 * Note: For shared memory tables, this pointer is valid only
 * while the shared memory is mapped.
 * 
 * @param pt Process table pointer
 * @param id Process ID to look up
 * @return Pointer to Process, NULL if not found
 */
Process *pt_get(ProcessTable *pt, int id);

/**
 * @brief Get process by index
 * 
 * @param pt Process table pointer
 * @param index Index in the table (0 to count-1)
 * @return Pointer to Process, NULL if invalid index
 */
Process *pt_get_by_index(ProcessTable *pt, int index);

/**
 * @brief Update a process in the table
 * 
 * Finds the process by ID and updates its data. Thread-safe.
 * 
 * @param pt Process table pointer
 * @param p Process with updated data (matched by ID)
 * @return 0 on success, -1 if not found
 */
int pt_update(ProcessTable *pt, Process *p);

/**
 * @brief Remove a process from the table
 * 
 * Removes the process and compacts the table. Thread-safe.
 * 
 * @param pt Process table pointer
 * @param id Process ID to remove
 * @return 0 on success, -1 if not found
 */
int pt_remove(ProcessTable *pt, int id);

/**
 * @brief Get number of processes in the table
 * 
 * @param pt Process table pointer
 * @return Number of processes
 */
int pt_count(ProcessTable *pt);

/**
 * @brief Reset all processes to initial state
 * 
 * Resets all processes to READY state with remaining_time = burst_time.
 * Used before running a new scheduling algorithm.
 * 
 * @param pt Process table pointer
 */
void pt_reset(ProcessTable *pt);

/**
 * @brief Destroy the process table
 * 
 * Frees all resources including shared memory if applicable.
 * 
 * @param pt Process table pointer
 */
void pt_destroy(ProcessTable *pt);

/**
 * @brief Lock the process table for exclusive access
 * 
 * @param pt Process table pointer
 */
void pt_lock(ProcessTable *pt);

/**
 * @brief Unlock the process table
 * 
 * @param pt Process table pointer
 */
void pt_unlock(ProcessTable *pt);

/**
 * @brief Print process table contents
 * 
 * @param pt Process table pointer
 */
void pt_print(ProcessTable *pt);

#endif /* PROCESS_TABLE_H */
