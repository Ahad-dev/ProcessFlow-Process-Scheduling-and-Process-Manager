/**
 * @file ui.c
 * @brief Console User Interface implementation
 */

#include "ui.h"
#include "process.h"
#include "compare.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

UIContext *ui_init(ProcessTable *pt) {
    if (pt == NULL) {
        return NULL;
    }
    
    UIContext *ctx = (UIContext *)malloc(sizeof(UIContext));
    if (ctx == NULL) {
        perror("Failed to allocate UI context");
        return NULL;
    }
    
    ctx->pt = pt;
    ctx->config = scheduler_default_config();
    ctx->running = 1;
    ctx->mode = MODE_SIMULATION;
    
    return ctx;
}

void ui_destroy(UIContext *ctx) {
    if (ctx != NULL) {
        free(ctx);
    }
}

void ui_show_menu(UIContext *ctx) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║           ADVANCED CPU SCHEDULING & PROCESS MANAGER                ║\n");
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║  Current Mode: %-50s  ║\n", 
           ctx->mode == MODE_SIMULATION ? "Simulation (pthreads)" : "Real (fork/exec)");
    printf("║  Time Quantum: %-50d  ║\n", ctx->config.time_quantum);
    printf("║  Processes:    %-50d  ║\n", pt_count(ctx->pt));
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║  1. Add Process                                                    ║\n");
    printf("║  2. View Process Table                                             ║\n");
    printf("║  3. Run FCFS (First Come First Serve)                              ║\n");
    printf("║  4. Run SJF (Shortest Job First)                                   ║\n");
    printf("║  5. Run Priority Scheduling                                        ║\n");
    printf("║  6. Run Round Robin                                                ║\n");
    printf("║  7. Run Multilevel Queue (MLQ)                                     ║\n");
    printf("║  8. Run Multilevel Feedback Queue (MLFQ)                           ║\n");
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║  9. ★ Compare All & Recommend Best Algorithm ★                     ║\n");
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║  10. Set Time Quantum                                              ║\n");
    printf("║  11. Toggle Simulation/Real Mode                                   ║\n");
    printf("║  12. Clear Process Table                                           ║\n");
    printf("║  13. Load Sample Processes                                         ║\n");
    printf("║  14. Load Processes from File (enter path)                         ║\n");
    printf("║  0. Exit                                                           ║\n");
    printf("╚════════════════════════════════════════════════════════════════════╝\n");
    printf("\nEnter choice: ");
}

void ui_clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int ui_read_int(const char *prompt, int min, int max, int *result) {
    printf("%s", prompt);
    
    char buffer[64];
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return 0;
    }
    
    /* Remove newline */
    buffer[strcspn(buffer, "\n")] = '\0';
    
    /* Check for empty input */
    if (strlen(buffer) == 0) {
        return 0;
    }
    
    /* Parse integer */
    char *endptr;
    long val = strtol(buffer, &endptr, 10);
    
    /* Check for valid conversion */
    if (*endptr != '\0') {
        printf("Invalid input: not a number\n");
        return 0;
    }
    
    /* Range check */
    if (val < min || val > max) {
        printf("Value must be between %d and %d\n", min, max);
        return 0;
    }
    
    *result = (int)val;
    return 1;
}

int ui_add_process(UIContext *ctx) {
    int arrival, burst, priority;
    
    printf("\n--- Add New Process ---\n");
    
    if (!ui_read_int("Enter arrival time (0-1000): ", 0, 1000, &arrival)) {
        return UI_ERROR;
    }
    
    if (!ui_read_int("Enter burst time (1-100): ", 1, 100, &burst)) {
        return UI_ERROR;
    }
    
    if (!ui_read_int("Enter priority (0-99, lower=higher): ", 0, 99, &priority)) {
        return UI_ERROR;
    }
    
    Process *p = process_create(0, arrival, burst, priority);
    if (p == NULL) {
        printf("Failed to create process\n");
        return UI_ERROR;
    }
    
    int id = pt_add(ctx->pt, p);
    if (id < 0) {
        printf("Failed to add process to table\n");
        process_free(p);
        return UI_ERROR;
    }
    
    printf("Process P%d added successfully\n", id);
    process_free(p);  /* Free local copy; table has its own copy */
    
    return UI_OK;
}

void ui_show_process_table(UIContext *ctx) {
    printf("\n--- Process Table ---\n");
    pt_print(ctx->pt);
}

int ui_run_scheduler(UIContext *ctx, scheduling_algorithm_t alg) {
    if (pt_count(ctx->pt) == 0) {
        printf("\nNo processes in table! Add some processes first.\n");
        return UI_ERROR;
    }
    
    /* Update config mode */
    ctx->config.mode = ctx->mode;
    
    /* For verbose output, reduce time unit for faster simulation */
    ctx->config.time_unit_ms = 50;
    
    /* Create scheduler context */
    SchedulerContext *sched = scheduler_create(ctx->pt, ctx->config);
    if (sched == NULL) {
        printf("Failed to create scheduler\n");
        return UI_ERROR;
    }
    
    /* Run scheduler */
    int result = scheduler_run(sched, alg);
    
    /* Cleanup */
    scheduler_destroy(sched);
    
    return (result == 0) ? UI_OK : UI_ERROR;
}

void ui_toggle_mode(UIContext *ctx) {
    if (ctx->mode == MODE_SIMULATION) {
        ctx->mode = MODE_REAL;
        printf("\nSwitched to Real Mode (fork/exec)\n");
        printf("Note: Real mode uses actual process creation via fork()\n");
    } else {
        ctx->mode = MODE_SIMULATION;
        printf("\nSwitched to Simulation Mode (pthreads)\n");
    }
}

int ui_set_quantum(UIContext *ctx) {
    int quantum;
    
    printf("\n--- Set Time Quantum ---\n");
    printf("Current quantum: %d\n", ctx->config.time_quantum);
    
    if (!ui_read_int("Enter new quantum (1-100): ", 1, 100, &quantum)) {
        return UI_ERROR;
    }
    
    ctx->config.time_quantum = quantum;
    printf("Time quantum set to %d\n", quantum);
    
    return UI_OK;
}

static void ui_load_sample_processes(UIContext *ctx) {
    /* Clear existing processes by resetting */
    while (pt_count(ctx->pt) > 0) {
        Process *p = pt_get_by_index(ctx->pt, 0);
        if (p != NULL) {
            pt_remove(ctx->pt, p->id);
        }
    }
    
    /* Sample processes for demonstration */
    struct {
        int arrival;
        int burst;
        int priority;
    } samples[] = {
        {0, 5, 2},   /* P1 */
        {1, 3, 1},   /* P2 */
        {2, 8, 4},   /* P3 */
        {3, 6, 3},   /* P4 */
    };
    
    int count = sizeof(samples) / sizeof(samples[0]);
    
    for (int i = 0; i < count; i++) {
        Process *p = process_create(0, samples[i].arrival, 
                                    samples[i].burst, samples[i].priority);
        if (p != NULL) {
            pt_add(ctx->pt, p);
            process_free(p);
        }
    }
    
    printf("\nLoaded %d sample processes:\n", count);
    printf("  P1: arrival=0, burst=5, priority=2\n");
    printf("  P2: arrival=1, burst=3, priority=1\n");
    printf("  P3: arrival=2, burst=8, priority=4\n");
    printf("  P4: arrival=3, burst=6, priority=3\n");
}

static void ui_clear_process_table(UIContext *ctx) {
    while (pt_count(ctx->pt) > 0) {
        Process *p = pt_get_by_index(ctx->pt, 0);
        if (p != NULL) {
            pt_remove(ctx->pt, p->id);
        }
    }
    printf("\nProcess table cleared.\n");
}

int ui_process_command(UIContext *ctx, int choice) {
    switch (choice) {
        case 0:
            printf("\nExiting...\n");
            return UI_EXIT;
            
        case 1:
            ui_add_process(ctx);
            break;
            
        case 2:
            ui_show_process_table(ctx);
            break;
            
        case 3:
            ui_run_scheduler(ctx, ALG_FCFS);
            break;
            
        case 4: {
            int preemptive;
            printf("\n1. Non-Preemptive SJF\n");
            printf("2. Preemptive SJF (SRTF)\n");
            if (ui_read_int("Choose option (1-2): ", 1, 2, &preemptive)) {
                ui_run_scheduler(ctx, preemptive == 2 ? ALG_SJF_P : ALG_SJF_NP);
            }
            break;
        }
            
        case 5: {
            int preemptive;
            printf("\n1. Non-Preemptive Priority\n");
            printf("2. Preemptive Priority\n");
            if (ui_read_int("Choose option (1-2): ", 1, 2, &preemptive)) {
                ui_run_scheduler(ctx, preemptive == 2 ? ALG_PRIORITY_P : ALG_PRIORITY_NP);
            }
            break;
        }
            
        case 6:
            ui_run_scheduler(ctx, ALG_RR);
            break;
            
        case 7:
            ui_run_scheduler(ctx, ALG_MLQ);
            break;
            
        case 8:
            ui_run_scheduler(ctx, ALG_MLFQ);
            break;
            
        case 9: {
            /* Compare all algorithms and recommend best */
            if (pt_count(ctx->pt) == 0) {
                printf("\nNo processes in table! Add some processes first.\n");
            } else {
                /* First, analyze the scenario */
                analyze_scenario(ctx->pt);
                
                /* Then run all algorithms and compare */
                ComparisonResult cmp = compare_all_algorithms(ctx->pt, ctx->config);
                
                /* Print comparison table */
                compare_print_results(&cmp);
                
                /* Print recommendation */
                compare_print_recommendation(&cmp);
            }
            break;
        }
            
        case 10:
            ui_set_quantum(ctx);
            break;
            
        case 11:
            ui_toggle_mode(ctx);
            break;
            
        case 12:
            ui_clear_process_table(ctx);
            break;
            
        case 13:
            ui_load_sample_processes(ctx);
            break;

        case 14: {
            char path[256];
            printf("\nEnter scenario file path: ");
            if (fgets(path, sizeof(path), stdin) != NULL) {
                /* Remove trailing newline */
                size_t len = strlen(path);
                if (len > 0 && path[len-1] == '\n') {
                    path[len-1] = '\0';
                }
                if (strlen(path) > 0) {
                    int res = ui_load_scenario(ctx, path);
                    if (res != UI_OK) {
                        printf("Failed to load scenario from '%s'\n", path);
                    }
                } else {
                    printf("No file path entered.\n");
                }
            }
            break;
        }
            
        default:
            printf("\nInvalid choice. Please try again.\n");
            break;
    }
    
    return UI_OK;
}

int ui_run_interactive(UIContext *ctx) {
    int choice;
    
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║     Welcome to Advanced CPU Scheduling & Process Manager!          ║\n");
    printf("║                                                                    ║\n");
    printf("║  This simulator demonstrates various CPU scheduling algorithms:    ║\n");
    printf("║  - FCFS (First Come First Serve)                                   ║\n");
    printf("║  - SJF (Shortest Job First) - Preemptive & Non-Preemptive          ║\n");
    printf("║  - Priority Scheduling - Preemptive & Non-Preemptive               ║\n");
    printf("║  - Round Robin with configurable time quantum                      ║\n");
    printf("║  - Multilevel Queue (MLQ)                                          ║\n");
    printf("║  - Multilevel Feedback Queue (MLFQ)                                ║\n");
    printf("╚════════════════════════════════════════════════════════════════════╝\n");
    
    while (ctx->running) {
        ui_show_menu(ctx);
        
        if (!ui_read_int("", 0, 14, &choice)) {
            continue;
        }
        
        if (ui_process_command(ctx, choice) == UI_EXIT) {
            ctx->running = 0;
        }
    }
    
    return UI_OK;
}

/* Simple JSON-like scenario parser (basic implementation) */
int ui_load_scenario(UIContext *ctx, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        perror("Failed to open scenario file");
        return UI_ERROR;
    }
    
    /* Clear existing processes */
    ui_clear_process_table(ctx);
    
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        /* Simple parsing: look for "arrival", "burst", "priority" */
        int arrival = -1, burst = -1, priority = 0;
        
        /* Try to parse JSON-like format: {"arrival": X, "burst": Y, "priority": Z} */
        char *arr_ptr = strstr(line, "arrival");
        char *bur_ptr = strstr(line, "burst");
        char *pri_ptr = strstr(line, "priority");
        
        if (arr_ptr) {
            sscanf(arr_ptr, "arrival\": %d", &arrival);
            if (arrival < 0) sscanf(arr_ptr, "arrival\":%d", &arrival);
        }
        if (bur_ptr) {
            sscanf(bur_ptr, "burst\": %d", &burst);
            if (burst < 0) sscanf(bur_ptr, "burst\":%d", &burst);
        }
        if (pri_ptr) {
            sscanf(pri_ptr, "priority\": %d", &priority);
            if (priority < 0) sscanf(pri_ptr, "priority\":%d", &priority);
        }
        
        /* Also try simple CSV format: arrival,burst,priority */
        if (arrival < 0 || burst < 0) {
            if (sscanf(line, "%d,%d,%d", &arrival, &burst, &priority) >= 2) {
                /* CSV format worked */
            }
        }
        
        /* If we got valid values, create process */
        if (arrival >= 0 && burst > 0) {
            Process *p = process_create(0, arrival, burst, priority);
            if (p != NULL) {
                pt_add(ctx->pt, p);
                process_free(p);
            }
        }
    }
    
    fclose(fp);
    
    printf("Loaded %d processes from %s\n", pt_count(ctx->pt), filename);
    return UI_OK;
}

int ui_run_batch(UIContext *ctx, const char *scenario_file, scheduling_algorithm_t alg) {
    /* Load scenario */
    if (ui_load_scenario(ctx, scenario_file) != UI_OK) {
        return UI_ERROR;
    }
    
    /* Run scheduler */
    return ui_run_scheduler(ctx, alg);
}

void ui_print_usage(const char *program_name) {
    printf("Usage: %s [OPTIONS]\n\n", program_name);
    printf("Options:\n");
    printf("  --help, -h              Show this help message\n");
    printf("  --scenario FILE         Load processes from scenario file\n");
    printf("  --algorithm ALG         Run specific algorithm:\n");
    printf("                          fcfs, sjf, sjf-p, priority, priority-p, rr\n");
    printf("  --quantum N             Set time quantum for Round Robin (default: 4)\n");
    printf("  --mode MODE             Set mode: simulation or real\n");
    printf("  --verbose               Enable verbose output\n");
    printf("\nExamples:\n");
    printf("  %s                      Run interactive mode\n", program_name);
    printf("  %s --scenario test.json --algorithm rr --quantum 4\n", program_name);
    printf("  %s --scenario test.csv --algorithm fcfs\n", program_name);
}

int ui_parse_args(int argc, char *argv[], char **scenario_file,
                  scheduling_algorithm_t *alg, SchedulerConfig *config) {
    
    *scenario_file = NULL;
    *alg = ALG_FCFS;
    *config = scheduler_default_config();
    
    int batch_mode = 0;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            ui_print_usage(argv[0]);
            return -1;
        }
        else if (strcmp(argv[i], "--scenario") == 0 && i + 1 < argc) {
            *scenario_file = argv[++i];
            batch_mode = 1;
        }
        else if (strcmp(argv[i], "--algorithm") == 0 && i + 1 < argc) {
            i++;
            if (strcmp(argv[i], "fcfs") == 0) {
                *alg = ALG_FCFS;
            } else if (strcmp(argv[i], "sjf") == 0) {
                *alg = ALG_SJF_NP;
            } else if (strcmp(argv[i], "sjf-p") == 0 || strcmp(argv[i], "srtf") == 0) {
                *alg = ALG_SJF_P;
            } else if (strcmp(argv[i], "priority") == 0) {
                *alg = ALG_PRIORITY_NP;
            } else if (strcmp(argv[i], "priority-p") == 0) {
                *alg = ALG_PRIORITY_P;
            } else if (strcmp(argv[i], "rr") == 0) {
                *alg = ALG_RR;
            } else if (strcmp(argv[i], "mlq") == 0) {
                *alg = ALG_MLQ;
            } else if (strcmp(argv[i], "mlfq") == 0) {
                *alg = ALG_MLFQ;
            } else {
                printf("Unknown algorithm: %s\n", argv[i]);
                return -1;
            }
            batch_mode = 1;
        }
        else if (strcmp(argv[i], "--quantum") == 0 && i + 1 < argc) {
            config->time_quantum = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {
            i++;
            if (strcmp(argv[i], "real") == 0) {
                config->mode = MODE_REAL;
            } else {
                config->mode = MODE_SIMULATION;
            }
        }
        else if (strcmp(argv[i], "--verbose") == 0) {
            config->verbose = 1;
        }
    }
    
    return batch_mode;
}
