/**
 * @file metrics.c
 * @brief Scheduling metrics collection and Gantt chart implementation
 */

#include "metrics.h"
#include "process.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

SchedulerMetrics *metrics_create(int num_processes) {
    if (num_processes <= 0) {
        return NULL;
    }
    
    SchedulerMetrics *metrics = (SchedulerMetrics *)malloc(sizeof(SchedulerMetrics));
    if (metrics == NULL) {
        perror("Failed to allocate metrics");
        return NULL;
    }
    
    metrics->process_metrics = (ProcessMetrics *)calloc(num_processes, sizeof(ProcessMetrics));
    if (metrics->process_metrics == NULL) {
        perror("Failed to allocate process metrics");
        free(metrics);
        return NULL;
    }
    
    metrics->process_count = num_processes;
    metrics->avg_waiting_time = 0.0;
    metrics->avg_turnaround_time = 0.0;
    metrics->avg_response_time = 0.0;
    metrics->cpu_utilization = 0.0;
    metrics->total_time = 0;
    metrics->idle_time = 0;
    metrics->total_allocations = 0;
    metrics->total_bytes_allocated = 0;
    
    return metrics;
}

void metrics_destroy(SchedulerMetrics *metrics) {
    if (metrics == NULL) {
        return;
    }
    
    if (metrics->process_metrics != NULL) {
        free(metrics->process_metrics);
    }
    
    free(metrics);
}

void metrics_record_process(SchedulerMetrics *metrics, struct Process *proc, int index) {
    if (metrics == NULL || proc == NULL || index < 0 || index >= metrics->process_count) {
        return;
    }
    
    ProcessMetrics *pm = &metrics->process_metrics[index];
    
    pm->process_id = proc->id;
    pm->arrival_time = proc->arrival_time;
    pm->burst_time = proc->burst_time;
    pm->completion_time = proc->completion_time;
    pm->turnaround_time = proc->completion_time - proc->arrival_time;
    pm->waiting_time = pm->turnaround_time - proc->burst_time;
    pm->response_time = proc->start_time - proc->arrival_time;
}

void metrics_calculate_aggregates(SchedulerMetrics *metrics, int total_time) {
    if (metrics == NULL || metrics->process_count == 0) {
        return;
    }
    
    metrics->total_time = total_time;
    
    double total_waiting = 0.0;
    double total_turnaround = 0.0;
    double total_response = 0.0;
    int total_burst = 0;
    
    for (int i = 0; i < metrics->process_count; i++) {
        ProcessMetrics *pm = &metrics->process_metrics[i];
        total_waiting += pm->waiting_time;
        total_turnaround += pm->turnaround_time;
        total_response += pm->response_time;
        total_burst += pm->burst_time;
    }
    
    metrics->avg_waiting_time = total_waiting / metrics->process_count;
    metrics->avg_turnaround_time = total_turnaround / metrics->process_count;
    metrics->avg_response_time = total_response / metrics->process_count;
    
    /* Calculate CPU utilization */
    if (total_time > 0) {
        metrics->cpu_utilization = ((double)total_burst / total_time) * 100.0;
        metrics->idle_time = total_time - total_burst;
    }
}

void metrics_print_report(SchedulerMetrics *metrics, const char *algorithm_name) {
    if (metrics == NULL) {
        return;
    }
    
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║               SCHEDULING METRICS REPORT                            ║\n");
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Algorithm: %-55s ║\n", algorithm_name ? algorithm_name : "Unknown");
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Total Simulation Time:        %10d time units                ║\n", metrics->total_time);
    printf("║ Total Idle Time:              %10d time units                ║\n", metrics->idle_time);
    printf("║ CPU Utilization:              %10.2f %%                         ║\n", metrics->cpu_utilization);
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Average Waiting Time:         %10.2f time units                ║\n", metrics->avg_waiting_time);
    printf("║ Average Turnaround Time:      %10.2f time units                ║\n", metrics->avg_turnaround_time);
    printf("║ Average Response Time:        %10.2f time units                ║\n", metrics->avg_response_time);
    printf("╚════════════════════════════════════════════════════════════════════╝\n");
}

void metrics_print_process_table(SchedulerMetrics *metrics) {
    if (metrics == NULL) {
        return;
    }
    
    printf("\n");
    printf("╔═══════╦═════════╦═══════╦════════════╦════════════╦═════════╦══════════╗\n");
    printf("║ PID   ║ Arrival ║ Burst ║ Completion ║ Turnaround ║ Waiting ║ Response ║\n");
    printf("╠═══════╬═════════╬═══════╬════════════╬════════════╬═════════╬══════════╣\n");
    
    for (int i = 0; i < metrics->process_count; i++) {
        ProcessMetrics *pm = &metrics->process_metrics[i];
        printf("║  P%-3d ║   %3d   ║  %3d  ║    %4d    ║    %4d    ║   %3d   ║    %3d   ║\n",
               pm->process_id, pm->arrival_time, pm->burst_time,
               pm->completion_time, pm->turnaround_time,
               pm->waiting_time, pm->response_time);
    }
    
    printf("╚═══════╩═════════╩═══════╩════════════╩════════════╩═════════╩══════════╝\n");
}

GanttEntry *gantt_create(int initial_capacity) {
    if (initial_capacity <= 0) {
        initial_capacity = 100;
    }
    
    GanttEntry *gantt = (GanttEntry *)calloc(initial_capacity, sizeof(GanttEntry));
    return gantt;
}

GanttEntry *gantt_add(GanttEntry *gantt, int *count, int *capacity,
                      int pid, int start, int end) {
    if (gantt == NULL || count == NULL || capacity == NULL) {
        return NULL;
    }
    
    /* Expand if necessary */
    if (*count >= *capacity) {
        int new_capacity = (*capacity) * 2;
        GanttEntry *new_gantt = (GanttEntry *)realloc(gantt, 
                                                      new_capacity * sizeof(GanttEntry));
        if (new_gantt == NULL) {
            return gantt;  /* Return original on failure */
        }
        gantt = new_gantt;
        *capacity = new_capacity;
    }
    
    /* Merge with previous entry if same process */
    if (*count > 0 && gantt[*count - 1].process_id == pid &&
        gantt[*count - 1].end_time == start) {
        gantt[*count - 1].end_time = end;
    } else {
        gantt[*count].process_id = pid;
        gantt[*count].start_time = start;
        gantt[*count].end_time = end;
        (*count)++;
    }
    
    return gantt;
}

void gantt_destroy(GanttEntry *gantt) {
    if (gantt != NULL) {
        free(gantt);
    }
}

void gantt_print(GanttEntry *gantt, int count) {
    if (gantt == NULL || count <= 0) {
        printf("No Gantt chart data\n");
        return;
    }
    
    int total_time = gantt[count - 1].end_time;
    int max_width = 80;  /* Maximum width for display */
    
    /* Print header */
    printf("\n╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║                         GANTT CHART                                ║\n");
    printf("╚════════════════════════════════════════════════════════════════════╝\n\n");
    
    /* Calculate scale factor */
    double scale = 1.0;
    if (total_time > max_width / 2) {
        scale = (double)(max_width / 2) / total_time;
    }
    
    /* Top border */
    printf("┌");
    for (int i = 0; i < count; i++) {
        int duration = gantt[i].end_time - gantt[i].start_time;
        int width = (int)(duration * scale);
        if (width < 3) width = 3;
        
        for (int j = 0; j < width; j++) {
            printf("─");
        }
        if (i < count - 1) {
            printf("┬");
        }
    }
    printf("┐\n");
    
    /* Process labels */
    printf("│");
    for (int i = 0; i < count; i++) {
        int duration = gantt[i].end_time - gantt[i].start_time;
        int width = (int)(duration * scale);
        if (width < 3) width = 3;
        
        char label[16];
        if (gantt[i].process_id == 0) {
            snprintf(label, sizeof(label), "IDLE");
        } else {
            snprintf(label, sizeof(label), "P%d", gantt[i].process_id);
        }
        
        int label_len = strlen(label);
        int padding = (width - label_len) / 2;
        
        for (int j = 0; j < padding; j++) printf(" ");
        printf("%s", label);
        for (int j = 0; j < width - padding - label_len; j++) printf(" ");
        
        printf("│");
    }
    printf("\n");
    
    /* Bottom border */
    printf("└");
    for (int i = 0; i < count; i++) {
        int duration = gantt[i].end_time - gantt[i].start_time;
        int width = (int)(duration * scale);
        if (width < 3) width = 3;
        
        for (int j = 0; j < width; j++) {
            printf("─");
        }
        if (i < count - 1) {
            printf("┴");
        }
    }
    printf("┘\n");
    
    /* Time markers */
    printf("%d", gantt[0].start_time);
    int current_pos = (gantt[0].start_time >= 10) ? 2 : 1;
    
    for (int i = 0; i < count; i++) {
        int duration = gantt[i].end_time - gantt[i].start_time;
        int width = (int)(duration * scale);
        if (width < 3) width = 3;
        
        int end_time = gantt[i].end_time;
        char time_str[16];
        snprintf(time_str, sizeof(time_str), "%d", end_time);
        int time_len = strlen(time_str);
        
        int target_pos = current_pos + width;
        while (current_pos < target_pos) {
            printf(" ");
            current_pos++;
        }
        printf("%s", time_str);
        current_pos += time_len;
    }
    printf("\n\n");
    
    /* Process execution summary */
    printf("Execution order: ");
    for (int i = 0; i < count; i++) {
        if (gantt[i].process_id == 0) {
            printf("IDLE");
        } else {
            printf("P%d", gantt[i].process_id);
        }
        if (i < count - 1) {
            printf(" -> ");
        }
    }
    printf("\n");
}

void gantt_print_compact(GanttEntry *gantt, int count, int max_width) {
    if (gantt == NULL || count <= 0) {
        return;
    }
    
    printf("\nCompact Gantt: ");
    for (int i = 0; i < count && i < max_width; i++) {
        if (gantt[i].process_id == 0) {
            printf("[IDLE:%d-%d]", gantt[i].start_time, gantt[i].end_time);
        } else {
            printf("[P%d:%d-%d]", gantt[i].process_id, 
                   gantt[i].start_time, gantt[i].end_time);
        }
    }
    if (count > max_width) {
        printf("... (%d more entries)", count - max_width);
    }
    printf("\n");
}

void metrics_record_allocation(SchedulerMetrics *metrics, size_t bytes) {
    if (metrics == NULL) {
        return;
    }
    
    metrics->total_allocations++;
    metrics->total_bytes_allocated += bytes;
}

void metrics_print_memory_stats(SchedulerMetrics *metrics) {
    if (metrics == NULL) {
        return;
    }
    
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║                    MEMORY STATISTICS                               ║\n");
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Total Allocations:            %10zu                           ║\n", 
           metrics->total_allocations);
    printf("║ Total Bytes Allocated:        %10zu bytes                    ║\n", 
           metrics->total_bytes_allocated);
    printf("╚════════════════════════════════════════════════════════════════════╝\n");
}
