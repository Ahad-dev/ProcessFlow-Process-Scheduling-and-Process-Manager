/**
 * @file compare.c
 * @brief Algorithm comparison and recommendation implementation
 */

#include "compare.h"
#include "process.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <math.h>
#include <limits.h>

/* All algorithms to compare */
static const scheduling_algorithm_t all_algorithms[] = {
    ALG_FCFS,
    ALG_SJF_NP,
    ALG_SJF_P,
    ALG_PRIORITY_NP,
    ALG_PRIORITY_P,
    ALG_RR,
    ALG_MLQ,
    ALG_MLFQ
};

/**
 * @brief Create a copy of process table for testing
 */
static ProcessTable *copy_process_table(ProcessTable *src) {
    ProcessTable *copy = pt_create(MAX_PROCESSES, 0);
    if (copy == NULL) return NULL;
    
    int count = pt_count(src);
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(src, i);
        if (p != NULL) {
            Process *new_p = process_create(p->id, p->arrival_time, p->burst_time, p->priority);
            if (new_p != NULL) {
                pt_add(copy, new_p);
                process_free(new_p);
            }
        }
    }
    
    return copy;
}

ComparisonResult compare_all_algorithms(ProcessTable *pt, SchedulerConfig config) {
    ComparisonResult result;
    memset(&result, 0, sizeof(ComparisonResult));
    
    int num_algs = sizeof(all_algorithms) / sizeof(all_algorithms[0]);
    result.result_count = 0;
    
    /* Disable verbose output and timing delays for comparison runs */
    config.verbose = 0;
    config.time_unit_ms = 0;
    
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║            RUNNING ALL ALGORITHMS FOR COMPARISON                   ║\n");
    printf("╚════════════════════════════════════════════════════════════════════╝\n\n");
    
    for (int i = 0; i < num_algs; i++) {
        scheduling_algorithm_t alg = all_algorithms[i];
        
        /* Create a fresh copy of process table for each algorithm */
        ProcessTable *pt_copy = copy_process_table(pt);
        if (pt_copy == NULL) {
            fprintf(stderr, "Failed to copy process table for algorithm %d\n", i);
            continue;
        }
        
        /* Create scheduler context */
        SchedulerContext *ctx = scheduler_create(pt_copy, config);
        if (ctx == NULL) {
            pt_destroy(pt_copy);
            continue;
        }
        
        printf("  Running %-45s", scheduler_algorithm_name(alg));
        fflush(stdout);
        
        /* Run the algorithm */
        int run_result = scheduler_run(ctx, alg);
        
        if (run_result == 0) {
            AlgorithmResult *ar = &result.results[result.result_count];
            ar->algorithm = alg;
            ar->name = scheduler_algorithm_name(alg);
            ar->avg_waiting_time = ctx->metrics.avg_waiting_time;
            ar->avg_turnaround_time = ctx->metrics.avg_turnaround_time;
            ar->avg_response_time = ctx->metrics.avg_response_time;
            ar->cpu_utilization = ctx->metrics.cpu_utilization;
            ar->total_time = ctx->metrics.total_time;
            ar->valid = 1;
            result.result_count++;
            
            printf(" [OK]\n");
        } else {
            printf(" [FAILED]\n");
        }
        
        scheduler_destroy(ctx);
        pt_destroy(pt_copy);
    }
    
    printf("\n");
    
    /* Find best algorithms for each metric */
    double best_waiting = DBL_MAX;
    double best_turnaround = DBL_MAX;
    double best_response = DBL_MAX;
    
    result.best_waiting_time_idx = -1;
    result.best_turnaround_time_idx = -1;
    result.best_response_time_idx = -1;
    
    for (int i = 0; i < result.result_count; i++) {
        AlgorithmResult *ar = &result.results[i];
        if (!ar->valid) continue;
        
        if (ar->avg_waiting_time < best_waiting) {
            best_waiting = ar->avg_waiting_time;
            result.best_waiting_time_idx = i;
        }
        
        if (ar->avg_turnaround_time < best_turnaround) {
            best_turnaround = ar->avg_turnaround_time;
            result.best_turnaround_time_idx = i;
        }
        
        if (ar->avg_response_time < best_response) {
            best_response = ar->avg_response_time;
            result.best_response_time_idx = i;
        }
    }
    
    /* Calculate overall best using weighted scoring */
    /* Weights: Waiting Time (40%), Turnaround Time (35%), Response Time (25%) */
    double best_score = DBL_MAX;
    result.best_overall_idx = -1;
    
    for (int i = 0; i < result.result_count; i++) {
        AlgorithmResult *ar = &result.results[i];
        if (!ar->valid) continue;
        
        /* Normalize metrics (lower is better) */
        double score = (ar->avg_waiting_time * 0.40) + 
                      (ar->avg_turnaround_time * 0.35) + 
                      (ar->avg_response_time * 0.25);
        
        if (score < best_score) {
            best_score = score;
            result.best_overall_idx = i;
        }
    }
    
    /* Generate recommendation reason */
    if (result.best_overall_idx >= 0) {
        AlgorithmResult *best = &result.results[result.best_overall_idx];
        
        snprintf(result.recommendation_reason, sizeof(result.recommendation_reason),
                 "Based on weighted scoring (40%% waiting, 35%% turnaround, 25%% response):\n"
                 "  - Average Waiting Time: %.2f\n"
                 "  - Average Turnaround Time: %.2f\n"
                 "  - Average Response Time: %.2f\n"
                 "  - CPU Utilization: %.2f%%",
                 best->avg_waiting_time,
                 best->avg_turnaround_time,
                 best->avg_response_time,
                 best->cpu_utilization);
    }
    
    return result;
}

void compare_print_results(const ComparisonResult *result) {
    if (result == NULL || result->result_count == 0) {
        printf("No comparison results available.\n");
        return;
    }
    
    printf("╔═══════════════════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                              ALGORITHM COMPARISON RESULTS                                 ║\n");
    printf("╠═══════════════════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ %-44s │ %8s │ %10s │ %8s │ %6s  ║\n", 
           "Algorithm", "Wait", "Turnaround", "Response", "CPU %");
    printf("╠═══════════════════════════════════════════════════════════════════════════════════════════╣\n");
    
    for (int i = 0; i < result->result_count; i++) {
        const AlgorithmResult *ar = &result->results[i];
        if (!ar->valid) continue;
        
        char marker[8] = "   ";
        if (i == result->best_overall_idx) {
            strcpy(marker, " * ");  /* Use ASCII asterisk to avoid buffer issues */
        }
        
        printf("║%s%-41s │ %8.2f │ %10.2f │ %8.2f │ %5.1f%%   ║\n",
               marker, ar->name,
               ar->avg_waiting_time,
               ar->avg_turnaround_time,
               ar->avg_response_time,
               ar->cpu_utilization);
    }
    
    printf("╚═══════════════════════════════════════════════════════════════════════════════════════════╝\n");
    printf("\n★ = Recommended (Best Overall)\n");
}

void compare_print_recommendation(const ComparisonResult *result) {
    if (result == NULL || result->best_overall_idx < 0) {
        printf("Unable to make a recommendation.\n");
        return;
    }
    
    const AlgorithmResult *best = &result->results[result->best_overall_idx];
    
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                              ★ RECOMMENDED ALGORITHM ★                                    ║\n");
    printf("╠═══════════════════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║                                                                                           ║\n");
    printf("║   %s%-77s║\n", "Algorithm: ", best->name);
    printf("║                                                                                           ║\n");
    printf("╠═══════════════════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Performance Metrics:                                                                      ║\n");
    printf("║   • Average Waiting Time:    %8.2f time units                                          ║\n", best->avg_waiting_time);
    printf("║   • Average Turnaround Time: %8.2f time units                                          ║\n", best->avg_turnaround_time);
    printf("║   • Average Response Time:   %8.2f time units                                          ║\n", best->avg_response_time);
    printf("║   • CPU Utilization:         %8.2f %%                                                   ║\n", best->cpu_utilization);
    printf("║   • Total Execution Time:    %8d time units                                          ║\n", best->total_time);
    printf("╠═══════════════════════════════════════════════════════════════════════════════════════════╣\n");
    
    /* Print category winners if different from overall */
    printf("║ Category Winners:                                                                         ║\n");
    
    if (result->best_waiting_time_idx >= 0) {
        const AlgorithmResult *bw = &result->results[result->best_waiting_time_idx];
        printf("║   • Best Waiting Time:    %-40s (%.2f)                 ║\n", 
               bw->name, bw->avg_waiting_time);
    }
    
    if (result->best_turnaround_time_idx >= 0) {
        const AlgorithmResult *bt = &result->results[result->best_turnaround_time_idx];
        printf("║   • Best Turnaround Time: %-40s (%.2f)                ║\n", 
               bt->name, bt->avg_turnaround_time);
    }
    
    if (result->best_response_time_idx >= 0) {
        const AlgorithmResult *br = &result->results[result->best_response_time_idx];
        printf("║   • Best Response Time:   %-40s (%.2f)                 ║\n", 
               br->name, br->avg_response_time);
    }
    
    printf("╚═══════════════════════════════════════════════════════════════════════════════════════════╝\n");
}

void analyze_scenario(ProcessTable *pt) {
    if (pt == NULL || pt_count(pt) == 0) {
        printf("No processes to analyze.\n");
        return;
    }
    
    int count = pt_count(pt);
    
    /* Calculate process characteristics */
    double total_burst = 0;
    double total_priority = 0;
    int min_burst = INT_MAX;
    int max_burst = 0;
    int min_arrival = INT_MAX;
    int max_arrival = 0;
    int min_priority = INT_MAX;
    int max_priority = 0;
    int same_arrival = 1;
    int first_arrival = -1;
    
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(pt, i);
        if (p == NULL) continue;
        
        total_burst += p->burst_time;
        total_priority += p->priority;
        
        if (p->burst_time < min_burst) min_burst = p->burst_time;
        if (p->burst_time > max_burst) max_burst = p->burst_time;
        if (p->arrival_time < min_arrival) min_arrival = p->arrival_time;
        if (p->arrival_time > max_arrival) max_arrival = p->arrival_time;
        if (p->priority < min_priority) min_priority = p->priority;
        if (p->priority > max_priority) max_priority = p->priority;
        
        if (first_arrival < 0) {
            first_arrival = p->arrival_time;
        } else if (p->arrival_time != first_arrival) {
            same_arrival = 0;
        }
    }
    
    double avg_burst = total_burst / count;
    double avg_priority = total_priority / count;
    double burst_variance = 0;
    double priority_variance = 0;
    
    /* Calculate variance */
    for (int i = 0; i < count; i++) {
        Process *p = pt_get_by_index(pt, i);
        if (p == NULL) continue;
        
        burst_variance += (p->burst_time - avg_burst) * (p->burst_time - avg_burst);
        priority_variance += (p->priority - avg_priority) * (p->priority - avg_priority);
    }
    burst_variance /= count;
    priority_variance /= count;
    
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                              SCENARIO ANALYSIS                                            ║\n");
    printf("╠═══════════════════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Process Count:     %d                                                                      ║\n", count);
    printf("║                                                                                           ║\n");
    printf("║ Burst Time Analysis:                                                                      ║\n");
    printf("║   • Range:    %d - %d                                                                       ║\n", min_burst, max_burst);
    printf("║   • Average:  %.2f                                                                        ║\n", avg_burst);
    printf("║   • Variance: %.2f                                                                        ║\n", burst_variance);
    printf("║                                                                                           ║\n");
    printf("║ Arrival Pattern:                                                                          ║\n");
    printf("║   • Range:    %d - %d                                                                       ║\n", min_arrival, max_arrival);
    printf("║   • Pattern:  %s                                                                   ║\n", 
           same_arrival ? "Simultaneous" : "Staggered");
    printf("║                                                                                           ║\n");
    printf("║ Priority Analysis:                                                                        ║\n");
    printf("║   • Range:    %d - %d                                                                       ║\n", min_priority, max_priority);
    printf("║   • Variance: %.2f                                                                        ║\n", priority_variance);
    printf("╠═══════════════════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ PRELIMINARY SUGGESTIONS (Before running comparison):                                      ║\n");
    printf("╠═══════════════════════════════════════════════════════════════════════════════════════════╣\n");
    
    /* Make suggestions based on characteristics */
    if (burst_variance < 2.0) {
        printf("║ • Low burst variance: FCFS or Round Robin may work well                                  ║\n");
    } else {
        printf("║ • High burst variance: SJF (SRTF) likely to minimize waiting time                         ║\n");
    }
    
    if (same_arrival) {
        printf("║ • All processes arrive together: SJF will be optimal for waiting time                    ║\n");
    } else if (max_arrival - min_arrival > avg_burst) {
        printf("║ • Spread arrivals: Preemptive algorithms (SRTF, MLFQ) may be beneficial                  ║\n");
    }
    
    if (priority_variance > 2.0) {
        printf("║ • High priority variance: Priority scheduling or MLQ recommended                         ║\n");
    }
    
    if (count > 5) {
        printf("║ • Many processes: MLFQ adapts well to mixed workloads                                    ║\n");
    }
    
    if (max_burst > avg_burst * 2) {
        printf("║ • Some long processes: MLFQ prevents starvation with priority boost                      ║\n");
    }
    
    printf("╚═══════════════════════════════════════════════════════════════════════════════════════════╝\n");
}
