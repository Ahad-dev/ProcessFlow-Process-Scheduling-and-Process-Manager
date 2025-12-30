/**
 * @file main.c
 * @brief Main entry point for CPU Scheduler
 * 
 * Advanced CPU Scheduling & Process Manager
 * Demonstrates core Operating System concepts:
 * - CPU Scheduling (FCFS, SJF, Priority, Round Robin)
 * - Process management with shared memory
 * - Thread synchronization
 * - IPC mechanisms
 */

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>

#include "process.h"
#include "process_table.h"
#include "scheduler.h"
#include "ipc.h"
#include "ui.h"
#include "metrics.h"

/* Global state for signal handling cleanup */
static ProcessTable *g_process_table = NULL;
static int g_use_shared_memory = 0;

/**
 * @brief Signal handler for graceful cleanup
 */
static void signal_handler(int sig) {
    printf("\n\nReceived signal %d, cleaning up...\n", sig);
    
    /* Cleanup IPC resources */
    ipc_cleanup_all();
    
    /* Cleanup process table */
    if (g_process_table != NULL) {
        pt_destroy(g_process_table);
        g_process_table = NULL;
    }
    
    printf("Cleanup complete. Exiting.\n");
    exit(0);
}

/**
 * @brief Setup signal handlers
 */
static void setup_signal_handlers(void) {
    struct sigaction sa;
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    
    sigaction(SIGINT, &sa, NULL);   /* Ctrl+C */
    sigaction(SIGTERM, &sa, NULL);  /* Termination request */
}

/**
 * @brief Print program banner
 */
static void print_banner(void) {
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                                                                           ║\n");
    printf("║      ██████╗██████╗ ██╗   ██╗    ███████╗ ██████╗██╗  ██╗███████╗██████╗  ║\n");
    printf("║     ██╔════╝██╔══██╗██║   ██║    ██╔════╝██╔════╝██║  ██║██╔════╝██╔══██╗ ║\n");
    printf("║     ██║     ██████╔╝██║   ██║    ███████╗██║     ███████║█████╗  ██║  ██║ ║\n");
    printf("║     ██║     ██╔═══╝ ██║   ██║    ╚════██║██║     ██╔══██║██╔══╝  ██║  ██║ ║\n");
    printf("║     ╚██████╗██║     ╚██████╔╝    ███████║╚██████╗██║  ██║███████╗██████╔╝ ║\n");
    printf("║      ╚═════╝╚═╝      ╚═════╝     ╚══════╝ ╚═════╝╚═╝  ╚═╝╚══════╝╚═════╝  ║\n");
    printf("║                                                                           ║\n");
    printf("║           Advanced CPU Scheduling & Process Manager v1.0                  ║\n");
    printf("║                                                                           ║\n");
    printf("║   Demonstrates: Scheduling Algorithms | Shared Memory | Synchronization   ║\n");
    printf("║                                                                           ║\n");
    printf("╚═══════════════════════════════════════════════════════════════════════════╝\n");
    printf("\n");
}

int main(int argc, char *argv[]) {
    /* Setup signal handlers for graceful cleanup */
    setup_signal_handlers();
    
    /* Parse command line arguments */
    char *scenario_file = NULL;
    scheduling_algorithm_t algorithm;
    SchedulerConfig config;
    
    int batch_mode = ui_parse_args(argc, argv, &scenario_file, &algorithm, &config);
    
    if (batch_mode < 0) {
        /* Help was shown or error occurred */
        return (batch_mode == -1) ? 0 : 1;
    }
    
    /* Determine if we should use shared memory based on mode */
    g_use_shared_memory = (config.mode == MODE_REAL);
    
    /* Create process table */
    g_process_table = pt_create(MAX_PROCESSES, g_use_shared_memory);
    if (g_process_table == NULL) {
        fprintf(stderr, "Failed to create process table\n");
        return 1;
    }
    
    /* Print banner */
    print_banner();
    
    if (batch_mode) {
        /* Batch mode: run single algorithm on scenario file */
        UIContext *ui = ui_init(g_process_table);
        if (ui == NULL) {
            pt_destroy(g_process_table);
            return 1;
        }
        
        ui->config = config;
        ui->mode = config.mode;
        
        int result;
        if (scenario_file != NULL) {
            result = ui_run_batch(ui, scenario_file, algorithm);
        } else {
            printf("Error: Batch mode requires --scenario file\n");
            result = UI_ERROR;
        }
        
        ui_destroy(ui);
        pt_destroy(g_process_table);
        ipc_cleanup_all();
        
        return (result == UI_OK) ? 0 : 1;
    } else {
        /* Interactive mode */
        UIContext *ui = ui_init(g_process_table);
        if (ui == NULL) {
            pt_destroy(g_process_table);
            return 1;
        }
        
        ui->config = config;
        
        /* Run interactive UI */
        int result = ui_run_interactive(ui);
        
        /* Cleanup */
        ui_destroy(ui);
        pt_destroy(g_process_table);
        g_process_table = NULL;
        ipc_cleanup_all();
        
        printf("\nThank you for using CPU Scheduler!\n");
        
        return (result == UI_OK) ? 0 : 1;
    }
}
