/**
 * @file compare.h
 * @brief Algorithm comparison and recommendation system
 * 
 * Provides functionality to run all scheduling algorithms on a scenario
 * and recommend the best algorithm based on performance metrics.
 */

#ifndef COMPARE_H
#define COMPARE_H

#include "scheduler.h"
#include "process_table.h"

/* Number of algorithms to compare */
#define NUM_ALGORITHMS 8

/**
 * @struct AlgorithmResult
 * @brief Results from running a single algorithm
 */
typedef struct {
    scheduling_algorithm_t algorithm;
    const char *name;
    double avg_waiting_time;
    double avg_turnaround_time;
    double avg_response_time;
    double cpu_utilization;
    int total_time;
    int valid;  /* 1 if algorithm ran successfully */
} AlgorithmResult;

/**
 * @struct ComparisonResult
 * @brief Results from comparing all algorithms
 */
typedef struct {
    AlgorithmResult results[NUM_ALGORITHMS];
    int result_count;
    
    /* Best algorithm indices for each metric */
    int best_waiting_time_idx;
    int best_turnaround_time_idx;
    int best_response_time_idx;
    int best_overall_idx;
    
    /* Recommendation reason */
    char recommendation_reason[512];
} ComparisonResult;

/**
 * @brief Run all scheduling algorithms and compare results
 * 
 * Runs each algorithm on a copy of the process table and collects metrics.
 * 
 * @param pt Process table with processes to schedule
 * @param config Scheduler configuration
 * @return ComparisonResult with all algorithm results and recommendations
 */
ComparisonResult compare_all_algorithms(ProcessTable *pt, SchedulerConfig config);

/**
 * @brief Print comparison results table
 * 
 * @param result Comparison results to print
 */
void compare_print_results(const ComparisonResult *result);

/**
 * @brief Print algorithm recommendation
 * 
 * @param result Comparison results with recommendation
 */
void compare_print_recommendation(const ComparisonResult *result);

/**
 * @brief Analyze process characteristics and suggest algorithms
 * 
 * Analyzes burst times, arrival patterns, and priorities to suggest
 * which algorithms might work best without running them.
 * 
 * @param pt Process table to analyze
 */
void analyze_scenario(ProcessTable *pt);

#endif /* COMPARE_H */
