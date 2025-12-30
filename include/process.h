/**
 * @file process.h
 * @brief Process data structure and lifecycle management
 * 
 * Defines the Process structure representing a process in the CPU scheduler.
 * Provides functions for process creation, destruction, and state management.
 * 
 * Process states follow standard OS process lifecycle:
 * READY -> RUNNING -> WAITING/TERMINATED
 * 
 * Priority convention: Lower value = Higher priority (0 is highest)
 */

#ifndef PROCESS_H
#define PROCESS_H

#include <pthread.h>
#include <sys/types.h>
#include <semaphore.h>

/* Process states following standard OS process lifecycle */
typedef enum {
    READY,      /* Process is ready to execute */
    RUNNING,    /* Process is currently executing on CPU */
    WAITING,    /* Process is waiting for I/O or event */
    TERMINATED  /* Process has completed execution */
} proc_state_t;

/**
 * @struct Process
 * @brief Represents a process in the scheduling system
 */
typedef struct Process {
    int id;                     /* Internal sequential ID (1, 2, 3, ...) */
    pid_t pid;                  /* Real Linux PID from fork(), 0 if simulated */
    int arrival_time;           /* Time when process arrives (time units) */
    int burst_time;             /* Original CPU burst time required */
    int remaining_time;         /* Remaining burst time (for preemption) */
    int priority;               /* Priority level (lower = higher priority) */
    proc_state_t state;         /* Current process state */
    int start_time;             /* Time when process first started (for response time) */
    int completion_time;        /* Time when process completed (for turnaround) */
    int waiting_time;           /* Total waiting time */
    pthread_t thread;           /* Simulation thread ID */
    sem_t *run_sem;             /* Semaphore to signal this process to run */
    int has_started;            /* Flag: 1 if process has started execution */
} Process;

/**
 * @brief Create a new process with given parameters
 * 
 * Allocates memory for a new Process structure and initializes all fields.
 * The process starts in READY state with remaining_time = burst_time.
 * 
 * @param id Unique process identifier
 * @param arrival Arrival time in time units
 * @param burst CPU burst time required
 * @param priority Priority level (lower = higher priority)
 * @return Pointer to newly created Process, NULL on failure
 */
Process *process_create(int id, int arrival, int burst, int priority);

/**
 * @brief Free memory associated with a process
 * 
 * Cleans up all resources including semaphores and frees the structure.
 * 
 * @param p Pointer to Process to free
 */
void process_free(Process *p);

/**
 * @brief Get string representation of process state
 * 
 * @param state Process state enum value
 * @return Constant string describing the state
 */
const char *process_state_str(proc_state_t state);

/**
 * @brief Copy process data (shallow copy for shared memory)
 * 
 * @param dest Destination process pointer
 * @param src Source process pointer
 */
void process_copy(Process *dest, const Process *src);

/**
 * @brief Validate process parameters
 * 
 * @param arrival Arrival time
 * @param burst Burst time
 * @param priority Priority value
 * @return 1 if valid, 0 if invalid
 */
int process_validate(int arrival, int burst, int priority);

#endif /* PROCESS_H */
