/**
 * @file metrics.h
 * @brief Scheduling metrics collection and Gantt chart display
 * 
 * Provides structures and functions for collecting and displaying
 * scheduling performance metrics including:
 * - Waiting time
 * - Turnaround time
 * - Response time
 * - CPU utilization
 * 
 * Also provides ASCII Gantt chart visualization.
 */

#ifndef METRICS_H
#define METRICS_H

#include <stddef.h>

/* Forward declaration */
struct Process;

/**
 * @struct GanttEntry
 * @brief Single entry in Gantt chart
 */
typedef struct GanttEntry {
    int process_id;     /* Process ID (0 for idle) */
    int start_time;     /* Start time of this slice */
    int end_time;       /* End time of this slice */
} GanttEntry;

/**
 * @struct ProcessMetrics
 * @brief Metrics for a single process
 */
typedef struct {
    int process_id;
    int arrival_time;
    int burst_time;
    int completion_time;
    int turnaround_time;    /* completion - arrival */
    int waiting_time;       /* turnaround - burst */
    int response_time;      /* first_start - arrival */
} ProcessMetrics;

/**
 * @struct SchedulerMetrics
 * @brief Aggregate metrics for a scheduling run
 */
typedef struct {
    ProcessMetrics *process_metrics;    /* Array of per-process metrics */
    int process_count;                  /* Number of processes */
    
    /* Aggregate metrics */
    double avg_waiting_time;
    double avg_turnaround_time;
    double avg_response_time;
    double cpu_utilization;
    int total_time;                     /* Total simulation time */
    int idle_time;                      /* Total idle time */
    
    /* Memory statistics */
    size_t total_allocations;
    size_t total_bytes_allocated;
} SchedulerMetrics;

/**
 * @brief Initialize scheduler metrics structure
 * 
 * @param num_processes Number of processes to track
 * @return Pointer to SchedulerMetrics, NULL on failure
 */
SchedulerMetrics *metrics_create(int num_processes);

/**
 * @brief Destroy metrics structure
 * 
 * @param metrics Metrics to destroy
 */
void metrics_destroy(SchedulerMetrics *metrics);

/**
 * @brief Record metrics for a single process
 * 
 * @param metrics Metrics structure
 * @param proc Process to record metrics for
 * @param index Index in process_metrics array
 */
void metrics_record_process(SchedulerMetrics *metrics, struct Process *proc, int index);

/**
 * @brief Calculate aggregate metrics
 * 
 * Computes averages and totals from individual process metrics.
 * Should be called after all process metrics are recorded.
 * 
 * @param metrics Metrics structure
 * @param total_time Total simulation time
 */
void metrics_calculate_aggregates(SchedulerMetrics *metrics, int total_time);

/**
 * @brief Print detailed metrics report
 * 
 * @param metrics Metrics structure
 * @param algorithm_name Name of scheduling algorithm
 */
void metrics_print_report(SchedulerMetrics *metrics, const char *algorithm_name);

/**
 * @brief Print individual process metrics table
 * 
 * @param metrics Metrics structure
 */
void metrics_print_process_table(SchedulerMetrics *metrics);

/**
 * @brief Create Gantt chart entry array
 * 
 * @param initial_capacity Initial capacity
 * @return Pointer to GanttEntry array, NULL on failure
 */
GanttEntry *gantt_create(int initial_capacity);

/**
 * @brief Add entry to Gantt chart
 * 
 * @param gantt Gantt chart array (may be reallocated)
 * @param count Current count of entries
 * @param capacity Current capacity (updated if reallocated)
 * @param pid Process ID
 * @param start Start time
 * @param end End time
 * @return Updated Gantt chart pointer (may differ if reallocated)
 */
GanttEntry *gantt_add(GanttEntry *gantt, int *count, int *capacity,
                      int pid, int start, int end);

/**
 * @brief Destroy Gantt chart
 * 
 * @param gantt Gantt chart to destroy
 */
void gantt_destroy(GanttEntry *gantt);

/**
 * @brief Print ASCII Gantt chart
 * 
 * @param gantt Gantt chart entries
 * @param count Number of entries
 */
void gantt_print(GanttEntry *gantt, int count);

/**
 * @brief Print compact Gantt chart (for long schedules)
 * 
 * @param gantt Gantt chart entries
 * @param count Number of entries
 * @param max_width Maximum width in characters
 */
void gantt_print_compact(GanttEntry *gantt, int count, int max_width);

/**
 * @brief Record memory allocation
 * 
 * @param metrics Metrics structure
 * @param bytes Bytes allocated
 */
void metrics_record_allocation(SchedulerMetrics *metrics, size_t bytes);

/**
 * @brief Print memory statistics
 * 
 * @param metrics Metrics structure
 */
void metrics_print_memory_stats(SchedulerMetrics *metrics);

#endif /* METRICS_H */
