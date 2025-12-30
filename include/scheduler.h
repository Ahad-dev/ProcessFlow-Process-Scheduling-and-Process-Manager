/**
 * @file scheduler.h
 * @brief CPU Scheduler orchestration and algorithm definitions
 * 
 * Provides the main scheduler interface and configuration structures.
 * Supports multiple scheduling algorithms: FCFS, SJF, Priority, Round Robin.
 * 
 * The scheduler operates in two modes:
 * - Simulation mode: Uses pthreads to simulate process execution
 * - Real mode: Uses fork/exec to create actual OS processes
 */

#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process_table.h"
#include "metrics.h"

/* Scheduling algorithm types */
typedef enum {
    ALG_FCFS,           /* First Come First Serve */
    ALG_SJF_NP,         /* Shortest Job First (Non-preemptive) */
    ALG_SJF_P,          /* Shortest Job First (Preemptive - SRTF) */
    ALG_PRIORITY_NP,    /* Priority (Non-preemptive) */
    ALG_PRIORITY_P,     /* Priority (Preemptive) */
    ALG_RR,             /* Round Robin */
    ALG_MLQ,            /* Multilevel Queue */
    ALG_MLFQ            /* Multilevel Feedback Queue */
} scheduling_algorithm_t;

/* Execution mode */
typedef enum {
    MODE_SIMULATION,      /* Use pthreads to simulate */
    MODE_REAL             /* Use fork/exec for real processes */
} execution_mode_t;

/**
 * @struct SchedulerConfig
 * @brief Configuration for scheduler execution
 */
typedef struct {
    int time_quantum;           /* Time quantum for Round Robin */
    execution_mode_t mode;      /* Simulation or real mode */
    int verbose;                /* Verbose output flag */
    int time_unit_ms;           /* Milliseconds per time unit (default: 100) */
    int mlq_queues;             /* Number of MLQ/MLFQ queues (default: 3) */
    int mlfq_boost_interval;    /* MLFQ aging/boost interval (default: 20) */
} SchedulerConfig;

/**
 * @struct SchedulerContext
 * @brief Runtime context for scheduler
 */
typedef struct {
    ProcessTable *pt;           /* Process table */
    SchedulerConfig config;     /* Configuration */
    int current_time;           /* Current simulation time */
    Process *running_process;   /* Currently running process */
    SchedulerMetrics metrics;   /* Collected metrics */
    GanttEntry *gantt;          /* Gantt chart entries */
    int gantt_count;            /* Number of Gantt entries */
    int gantt_capacity;         /* Capacity of Gantt array */
    pthread_mutex_t sched_mutex;/* Scheduler mutex */
    pthread_cond_t sched_cond;  /* Scheduler condition variable */
    int scheduler_running;      /* Flag: scheduler is active */
} SchedulerContext;

/**
 * @brief Get default scheduler configuration
 * 
 * @return Default SchedulerConfig with quantum=4, simulation mode
 */
SchedulerConfig scheduler_default_config(void);

/**
 * @brief Create a scheduler context
 * 
 * @param pt Process table to schedule
 * @param config Scheduler configuration
 * @return Pointer to SchedulerContext, NULL on failure
 */
SchedulerContext *scheduler_create(ProcessTable *pt, SchedulerConfig config);

/**
 * @brief Destroy scheduler context
 * 
 * @param ctx Scheduler context to destroy
 */
void scheduler_destroy(SchedulerContext *ctx);

/**
 * @brief Run the scheduler with specified algorithm
 * 
 * Executes the scheduling simulation and collects metrics.
 * 
 * @param ctx Scheduler context
 * @param alg Scheduling algorithm to use
 * @return 0 on success, -1 on failure
 */
int scheduler_run(SchedulerContext *ctx, scheduling_algorithm_t alg);

/**
 * @brief Get string name of scheduling algorithm
 * 
 * @param alg Algorithm enum value
 * @return String name of algorithm
 */
const char *scheduler_algorithm_name(scheduling_algorithm_t alg);

/* Algorithm-specific scheduling functions */

/**
 * @brief Run FCFS (First Come First Serve) scheduling
 */
int schedule_fcfs(SchedulerContext *ctx);

/**
 * @brief Run SJF (Shortest Job First) scheduling
 * @param preemptive 1 for preemptive (SRTF), 0 for non-preemptive
 */
int schedule_sjf(SchedulerContext *ctx, int preemptive);

/**
 * @brief Run Priority scheduling
 * @param preemptive 1 for preemptive, 0 for non-preemptive
 */
int schedule_priority(SchedulerContext *ctx, int preemptive);

/**
 * @brief Run Round Robin scheduling
 */
int schedule_rr(SchedulerContext *ctx);

/**
 * @brief Run Multilevel Queue scheduling
 * 
 * Uses 3 fixed priority queues:
 * - Queue 0 (priority 0-2): Round Robin, quantum=2
 * - Queue 1 (priority 3-5): Round Robin, quantum=4
 * - Queue 2 (priority 6+): FCFS
 */
int schedule_mlq(SchedulerContext *ctx);

/**
 * @brief Run Multilevel Feedback Queue scheduling
 * 
 * Uses 3 dynamic queues with feedback:
 * - All processes start in Queue 0
 * - Demotion on full quantum usage
 * - Periodic boost to prevent starvation
 */
int schedule_mlfq(SchedulerContext *ctx);

/* Helper functions for scheduler implementations */

/**
 * @brief Add entry to Gantt chart
 */
void scheduler_add_gantt(SchedulerContext *ctx, int pid, int start, int end);

/**
 * @brief Simulate one time unit of execution
 */
void scheduler_tick(SchedulerContext *ctx);

/**
 * @brief Check if all processes are terminated
 */
int scheduler_all_done(SchedulerContext *ctx);

/**
 * @brief Get number of ready processes at current time
 */
int scheduler_ready_count(SchedulerContext *ctx);

/**
 * @brief Sort processes for scheduling algorithm
 */
void scheduler_sort_by_arrival(Process **procs, int count);

#endif /* SCHEDULER_H */
