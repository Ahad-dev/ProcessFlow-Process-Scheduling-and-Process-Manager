/**
 * @file test_scheduler.c
 * @brief Unit tests for CPU scheduling algorithms
 * 
 * Tests each scheduling algorithm with known inputs and verifies
 * the expected metrics (average waiting time, turnaround time).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "process.h"
#include "process_table.h"
#include "scheduler.h"
#include "metrics.h"
#include "ipc.h"

/* Test result tracking */
static int tests_passed = 0;
static int tests_failed = 0;

/* Tolerance for floating point comparison */
#define EPSILON 0.01

/**
 * @brief Compare floating point values with tolerance
 */
static int float_equal(double a, double b) {
    return fabs(a - b) < EPSILON;
}

/**
 * @brief Assert helper macro
 */
#define ASSERT(condition, message) do { \
    if (!(condition)) { \
        printf("  FAILED: %s\n", message); \
        tests_failed++; \
        return 0; \
    } \
} while(0)

#define ASSERT_FLOAT_EQ(expected, actual, message) do { \
    if (!float_equal(expected, actual)) { \
        printf("  FAILED: %s (expected %.2f, got %.2f)\n", message, expected, actual); \
        tests_failed++; \
        return 0; \
    } \
} while(0)

/**
 * @brief Create test process table with given processes
 */
static ProcessTable *create_test_table(int processes[][3], int count) {
    ProcessTable *pt = pt_create(MAX_PROCESSES, 0);
    if (pt == NULL) return NULL;
    
    for (int i = 0; i < count; i++) {
        Process *p = process_create(0, processes[i][0], processes[i][1], processes[i][2]);
        if (p != NULL) {
            pt_add(pt, p);
            process_free(p);
        }
    }
    
    return pt;
}

/**
 * @brief Run scheduler and get metrics
 */
static int run_and_get_metrics(ProcessTable *pt, scheduling_algorithm_t alg,
                               int quantum, double *avg_waiting, double *avg_turnaround) {
    SchedulerConfig config = scheduler_default_config();
    config.time_quantum = quantum;
    config.verbose = 0;  /* Quiet mode for tests */
    config.time_unit_ms = 0;  /* No delay */
    
    SchedulerContext *ctx = scheduler_create(pt, config);
    if (ctx == NULL) return -1;
    
    int result = scheduler_run(ctx, alg);
    
    if (result == 0) {
        *avg_waiting = ctx->metrics.avg_waiting_time;
        *avg_turnaround = ctx->metrics.avg_turnaround_time;
    }
    
    scheduler_destroy(ctx);
    return result;
}

/*
 * TEST CASES
 * 
 * Test Case 1: FCFS
 * Processes: P1(0,5), P2(1,3), P3(2,8), P4(3,6)
 * Arrival: 0,1,2,3  Burst: 5,3,8,6
 * 
 * Gantt: P1(0-5) P2(5-8) P3(8-16) P4(16-22)
 * Completion: 5, 8, 16, 22
 * Turnaround: 5-0=5, 8-1=7, 16-2=14, 22-3=19 => Avg = 11.25
 * Waiting: 5-5=0, 7-3=4, 14-8=6, 19-6=13 => Avg = 5.75
 */
static int test_fcfs(void) {
    printf("\nTest: FCFS Scheduling\n");
    
    int processes[][3] = {
        {0, 5, 0},  /* arrival, burst, priority */
        {1, 3, 0},
        {2, 8, 0},
        {3, 6, 0}
    };
    
    ProcessTable *pt = create_test_table(processes, 4);
    ASSERT(pt != NULL, "Failed to create process table");
    
    double avg_waiting, avg_turnaround;
    int result = run_and_get_metrics(pt, ALG_FCFS, 4, &avg_waiting, &avg_turnaround);
    
    pt_destroy(pt);
    
    ASSERT(result == 0, "FCFS scheduling failed");
    ASSERT_FLOAT_EQ(5.75, avg_waiting, "Average waiting time");
    ASSERT_FLOAT_EQ(11.25, avg_turnaround, "Average turnaround time");
    
    printf("  PASSED: FCFS (Avg WT=%.2f, Avg TAT=%.2f)\n", avg_waiting, avg_turnaround);
    tests_passed++;
    return 1;
}

/*
 * TEST CASE 2: SJF Non-Preemptive
 * Processes: P1(0,6), P2(0,8), P3(0,7), P4(0,3)
 * All arrive at 0, order by burst: P4(3), P1(6), P3(7), P2(8)
 * 
 * Gantt: P4(0-3) P1(3-9) P3(9-16) P2(16-24)
 * Completion: 9, 24, 16, 3
 * Turnaround: 9, 24, 16, 3 => Avg = 13.0
 * Waiting: 3, 16, 9, 0 => Avg = 7.0
 */
static int test_sjf_nonpreemptive(void) {
    printf("\nTest: SJF Non-Preemptive Scheduling\n");
    
    int processes[][3] = {
        {0, 6, 0},
        {0, 8, 0},
        {0, 7, 0},
        {0, 3, 0}
    };
    
    ProcessTable *pt = create_test_table(processes, 4);
    ASSERT(pt != NULL, "Failed to create process table");
    
    double avg_waiting, avg_turnaround;
    int result = run_and_get_metrics(pt, ALG_SJF_NP, 4, &avg_waiting, &avg_turnaround);
    
    pt_destroy(pt);
    
    ASSERT(result == 0, "SJF NP scheduling failed");
    ASSERT_FLOAT_EQ(7.0, avg_waiting, "Average waiting time");
    ASSERT_FLOAT_EQ(13.0, avg_turnaround, "Average turnaround time");
    
    printf("  PASSED: SJF NP (Avg WT=%.2f, Avg TAT=%.2f)\n", avg_waiting, avg_turnaround);
    tests_passed++;
    return 1;
}

/*
 * TEST CASE 3: SJF Preemptive (SRTF)
 * Processes: P1(0,8), P2(1,4), P3(2,9), P4(3,5)
 * 
 * Time 0: P1 starts (remaining=8)
 * Time 1: P2 arrives (remaining=4 < 7), preempt P1, run P2
 * Time 2: P3 arrives (remaining=9 > 3), P2 continues
 * Time 3: P4 arrives (remaining=5 > 2), P2 continues
 * Time 5: P2 done, choose min(P1:7, P3:9, P4:5) = P4
 * Time 10: P4 done, choose P1 (7)
 * Time 17: P1 done, run P3
 * Time 26: P3 done
 * 
 * Completion: P1=17, P2=5, P3=26, P4=10
 * Turnaround: 17, 4, 24, 7 => Avg = 13.0
 * Waiting: 9, 0, 15, 2 => Avg = 6.5
 */
static int test_sjf_preemptive(void) {
    printf("\nTest: SJF Preemptive (SRTF) Scheduling\n");
    
    int processes[][3] = {
        {0, 8, 0},
        {1, 4, 0},
        {2, 9, 0},
        {3, 5, 0}
    };
    
    ProcessTable *pt = create_test_table(processes, 4);
    ASSERT(pt != NULL, "Failed to create process table");
    
    double avg_waiting, avg_turnaround;
    int result = run_and_get_metrics(pt, ALG_SJF_P, 4, &avg_waiting, &avg_turnaround);
    
    pt_destroy(pt);
    
    ASSERT(result == 0, "SJF P scheduling failed");
    ASSERT_FLOAT_EQ(6.5, avg_waiting, "Average waiting time");
    ASSERT_FLOAT_EQ(13.0, avg_turnaround, "Average turnaround time");
    
    printf("  PASSED: SJF Preemptive (Avg WT=%.2f, Avg TAT=%.2f)\n", avg_waiting, avg_turnaround);
    tests_passed++;
    return 1;
}

/*
 * TEST CASE 4: Priority Non-Preemptive
 * Processes: P1(0,10,3), P2(0,1,1), P3(0,2,4), P4(0,1,5), P5(0,5,2)
 * Priority order (lower=higher): P2(1), P5(2), P1(3), P3(4), P4(5)
 * 
 * Gantt: P2(0-1) P5(1-6) P1(6-16) P3(16-18) P4(18-19)
 * Turnaround: 16, 1, 18, 19, 6 => Avg = 12.0
 * Waiting: 6, 0, 16, 18, 1 => Avg = 8.2
 */
static int test_priority_nonpreemptive(void) {
    printf("\nTest: Priority Non-Preemptive Scheduling\n");
    
    int processes[][3] = {
        {0, 10, 3},  /* P1 */
        {0, 1, 1},   /* P2 - highest priority */
        {0, 2, 4},   /* P3 */
        {0, 1, 5},   /* P4 - lowest priority */
        {0, 5, 2}    /* P5 */
    };
    
    ProcessTable *pt = create_test_table(processes, 5);
    ASSERT(pt != NULL, "Failed to create process table");
    
    double avg_waiting, avg_turnaround;
    int result = run_and_get_metrics(pt, ALG_PRIORITY_NP, 4, &avg_waiting, &avg_turnaround);
    
    pt_destroy(pt);
    
    ASSERT(result == 0, "Priority NP scheduling failed");
    ASSERT_FLOAT_EQ(8.2, avg_waiting, "Average waiting time");
    ASSERT_FLOAT_EQ(12.0, avg_turnaround, "Average turnaround time");
    
    printf("  PASSED: Priority NP (Avg WT=%.2f, Avg TAT=%.2f)\n", avg_waiting, avg_turnaround);
    tests_passed++;
    return 1;
}

/*
 * TEST CASE 5: Round Robin (Quantum = 4)
 * Processes: P1(0,5), P2(1,3), P3(2,8), P4(3,6)
 * 
 * Time 0-4: P1 runs (remaining=1)
 * Time 4-7: P2 runs (done)
 * Time 7-11: P3 runs (remaining=4)
 * Time 11-15: P4 runs (remaining=2)
 * Time 15-16: P1 runs (done)
 * Time 16-20: P3 runs (done)
 * Time 20-22: P4 runs (done)
 * 
 * Completion: 16, 7, 20, 22
 * Turnaround: 16, 6, 18, 19 => Avg = 14.75
 * Waiting: 11, 3, 10, 13 => Avg = 9.25
 */
static int test_round_robin(void) {
    printf("\nTest: Round Robin Scheduling (Quantum=4)\n");
    
    int processes[][3] = {
        {0, 5, 0},
        {1, 3, 0},
        {2, 8, 0},
        {3, 6, 0}
    };
    
    ProcessTable *pt = create_test_table(processes, 4);
    ASSERT(pt != NULL, "Failed to create process table");
    
    double avg_waiting, avg_turnaround;
    int result = run_and_get_metrics(pt, ALG_RR, 4, &avg_waiting, &avg_turnaround);
    
    pt_destroy(pt);
    
    ASSERT(result == 0, "Round Robin scheduling failed");
    ASSERT_FLOAT_EQ(9.25, avg_waiting, "Average waiting time");
    ASSERT_FLOAT_EQ(14.75, avg_turnaround, "Average turnaround time");
    
    printf("  PASSED: Round Robin (Avg WT=%.2f, Avg TAT=%.2f)\n", avg_waiting, avg_turnaround);
    tests_passed++;
    return 1;
}

/*
 * TEST CASE 6: Round Robin (Quantum = 2)
 * Same processes, different quantum
 */
static int test_round_robin_q2(void) {
    printf("\nTest: Round Robin Scheduling (Quantum=2)\n");
    
    int processes[][3] = {
        {0, 5, 0},
        {1, 3, 0},
        {2, 8, 0},
        {3, 6, 0}
    };
    
    ProcessTable *pt = create_test_table(processes, 4);
    ASSERT(pt != NULL, "Failed to create process table");
    
    double avg_waiting, avg_turnaround;
    int result = run_and_get_metrics(pt, ALG_RR, 2, &avg_waiting, &avg_turnaround);
    
    pt_destroy(pt);
    
    ASSERT(result == 0, "Round Robin Q2 scheduling failed");
    
    /* Just verify it completes without errors */
    printf("  PASSED: Round Robin Q=2 (Avg WT=%.2f, Avg TAT=%.2f)\n", avg_waiting, avg_turnaround);
    tests_passed++;
    return 1;
}

/*
 * TEST CASE 7: Process validation
 */
static int test_process_validation(void) {
    printf("\nTest: Process Validation\n");
    
    /* Valid process */
    Process *p1 = process_create(1, 0, 5, 0);
    ASSERT(p1 != NULL, "Valid process should be created");
    process_free(p1);
    
    /* Invalid: negative arrival */
    Process *p2 = process_create(2, -1, 5, 0);
    ASSERT(p2 == NULL, "Negative arrival should be rejected");
    
    /* Invalid: zero burst */
    Process *p3 = process_create(3, 0, 0, 0);
    ASSERT(p3 == NULL, "Zero burst should be rejected");
    
    /* Invalid: negative burst */
    Process *p4 = process_create(4, 0, -5, 0);
    ASSERT(p4 == NULL, "Negative burst should be rejected");
    
    /* Invalid: negative priority */
    Process *p5 = process_create(5, 0, 5, -1);
    ASSERT(p5 == NULL, "Negative priority should be rejected");
    
    printf("  PASSED: Process validation\n");
    tests_passed++;
    return 1;
}

/*
 * TEST CASE 8: Process table operations
 */
static int test_process_table(void) {
    printf("\nTest: Process Table Operations\n");
    
    ProcessTable *pt = pt_create(10, 0);
    ASSERT(pt != NULL, "Process table should be created");
    ASSERT(pt_count(pt) == 0, "Initial count should be 0");
    
    /* Add processes */
    Process *p1 = process_create(0, 0, 5, 0);
    int id1 = pt_add(pt, p1);
    ASSERT(id1 > 0, "First process ID should be positive");
    ASSERT(pt_count(pt) == 1, "Count should be 1");
    process_free(p1);
    
    Process *p2 = process_create(0, 1, 3, 1);
    int id2 = pt_add(pt, p2);
    ASSERT(id2 > id1, "Second ID should be greater");
    ASSERT(pt_count(pt) == 2, "Count should be 2");
    process_free(p2);
    
    /* Get process */
    Process *found = pt_get(pt, id1);
    ASSERT(found != NULL, "Should find process by ID");
    ASSERT(found->burst_time == 5, "Found process should have correct burst");
    
    /* Update process */
    found->state = RUNNING;
    int update_result = pt_update(pt, found);
    ASSERT(update_result == 0, "Update should succeed");
    
    /* Remove process */
    int remove_result = pt_remove(pt, id1);
    ASSERT(remove_result == 0, "Remove should succeed");
    ASSERT(pt_count(pt) == 1, "Count should be 1 after remove");
    
    /* Try to get removed process */
    Process *not_found = pt_get(pt, id1);
    ASSERT(not_found == NULL, "Removed process should not be found");
    
    pt_destroy(pt);
    
    printf("  PASSED: Process table operations\n");
    tests_passed++;
    return 1;
}

/*
 * TEST CASE 9: Empty table handling
 */
static int test_empty_table(void) {
    printf("\nTest: Empty Table Handling\n");
    
    ProcessTable *pt = pt_create(10, 0);
    ASSERT(pt != NULL, "Process table should be created");
    
    SchedulerConfig config = scheduler_default_config();
    config.verbose = 0;
    config.time_unit_ms = 0;
    
    SchedulerContext *ctx = scheduler_create(pt, config);
    ASSERT(ctx != NULL, "Scheduler context should be created");
    
    /* Running on empty table should return error but not crash */
    int result = scheduler_run(ctx, ALG_FCFS);
    ASSERT(result != 0, "Empty table should return error");
    
    scheduler_destroy(ctx);
    pt_destroy(pt);
    
    printf("  PASSED: Empty table handling\n");
    tests_passed++;
    return 1;
}

/*
 * TEST CASE 10: Single process
 */
static int test_single_process(void) {
    printf("\nTest: Single Process Scheduling\n");
    
    int processes[][3] = {
        {0, 5, 0}
    };
    
    ProcessTable *pt = create_test_table(processes, 1);
    ASSERT(pt != NULL, "Failed to create process table");
    
    double avg_waiting, avg_turnaround;
    int result = run_and_get_metrics(pt, ALG_FCFS, 4, &avg_waiting, &avg_turnaround);
    
    pt_destroy(pt);
    
    ASSERT(result == 0, "Single process scheduling failed");
    ASSERT_FLOAT_EQ(0.0, avg_waiting, "Single process should have 0 waiting time");
    ASSERT_FLOAT_EQ(5.0, avg_turnaround, "Turnaround should equal burst time");
    
    printf("  PASSED: Single process (Avg WT=%.2f, Avg TAT=%.2f)\n", avg_waiting, avg_turnaround);
    tests_passed++;
    return 1;
}

/**
 * @brief Main test runner
 */
int main(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║              CPU SCHEDULER - UNIT TESTS                            ║\n");
    printf("╚════════════════════════════════════════════════════════════════════╝\n");
    
    /* Run all tests */
    test_fcfs();
    test_sjf_nonpreemptive();
    test_sjf_preemptive();
    test_priority_nonpreemptive();
    test_round_robin();
    test_round_robin_q2();
    test_process_validation();
    test_process_table();
    test_empty_table();
    test_single_process();
    
    /* Print summary */
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║                      TEST SUMMARY                                  ║\n");
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║  Tests Passed: %3d                                                 ║\n", tests_passed);
    printf("║  Tests Failed: %3d                                                 ║\n", tests_failed);
    printf("║  Total Tests:  %3d                                                 ║\n", tests_passed + tests_failed);
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    
    if (tests_failed == 0) {
        printf("║                    ALL TESTS PASSED! ✓                             ║\n");
    } else {
        printf("║                    SOME TESTS FAILED! ✗                            ║\n");
    }
    
    printf("╚════════════════════════════════════════════════════════════════════╝\n\n");
    
    /* Cleanup any IPC resources */
    ipc_cleanup_all();
    
    return (tests_failed == 0) ? 0 : 1;
}
