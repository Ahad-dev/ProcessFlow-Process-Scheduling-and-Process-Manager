/**
 * @file ui.h
 * @brief User Interface for CPU Scheduler
 * 
 * Provides a menu-driven console interface for interacting with
 * the CPU scheduler. Supports both interactive mode and automated
 * scenario file execution.
 */

#ifndef UI_H
#define UI_H

#include "process_table.h"
#include "scheduler.h"

/* UI return codes */
#define UI_OK           0
#define UI_EXIT         1
#define UI_ERROR       -1

/**
 * @struct UIContext
 * @brief Context for UI operations
 */
typedef struct {
    ProcessTable *pt;           /* Process table */
    SchedulerConfig config;     /* Scheduler configuration */
    int running;                /* Flag: UI is running */
    execution_mode_t mode;      /* Current execution mode */
} UIContext;

/**
 * @brief Initialize UI context
 * 
 * @param pt Process table to manage
 * @return Pointer to UIContext, NULL on failure
 */
UIContext *ui_init(ProcessTable *pt);

/**
 * @brief Destroy UI context
 * 
 * @param ctx UI context to destroy
 */
void ui_destroy(UIContext *ctx);

/**
 * @brief Run interactive UI main loop
 * 
 * Displays menu and processes user commands until exit.
 * 
 * @param ctx UI context
 * @return UI_OK on normal exit, UI_ERROR on error
 */
int ui_run_interactive(UIContext *ctx);

/**
 * @brief Display main menu
 * 
 * @param ctx UI context
 */
void ui_show_menu(UIContext *ctx);

/**
 * @brief Process user command
 * 
 * @param ctx UI context
 * @param choice Menu choice number
 * @return UI_OK, UI_EXIT, or UI_ERROR
 */
int ui_process_command(UIContext *ctx, int choice);

/**
 * @brief Add a new process interactively
 * 
 * Prompts user for arrival time, burst time, and priority.
 * 
 * @param ctx UI context
 * @return UI_OK on success, UI_ERROR on failure
 */
int ui_add_process(UIContext *ctx);

/**
 * @brief Display the process table
 * 
 * @param ctx UI context
 */
void ui_show_process_table(UIContext *ctx);

/**
 * @brief Run a scheduling algorithm
 * 
 * @param ctx UI context
 * @param alg Algorithm to run
 * @return UI_OK on success, UI_ERROR on failure
 */
int ui_run_scheduler(UIContext *ctx, scheduling_algorithm_t alg);

/**
 * @brief Toggle between simulation and real mode
 * 
 * @param ctx UI context
 */
void ui_toggle_mode(UIContext *ctx);

/**
 * @brief Set time quantum for Round Robin
 * 
 * @param ctx UI context
 * @return UI_OK on success, UI_ERROR on failure
 */
int ui_set_quantum(UIContext *ctx);

/**
 * @brief Load processes from scenario file (JSON)
 * 
 * @param ctx UI context
 * @param filename Path to JSON scenario file
 * @return UI_OK on success, UI_ERROR on failure
 */
int ui_load_scenario(UIContext *ctx, const char *filename);

/**
 * @brief Run non-interactive mode with scenario file
 * 
 * @param ctx UI context
 * @param scenario_file Path to scenario file
 * @param alg Algorithm to run
 * @return UI_OK on success, UI_ERROR on failure
 */
int ui_run_batch(UIContext *ctx, const char *scenario_file, scheduling_algorithm_t alg);

/**
 * @brief Parse command line arguments
 * 
 * @param argc Argument count
 * @param argv Argument values
 * @param scenario_file Output: scenario file path (if provided)
 * @param alg Output: algorithm (if provided)
 * @param config Output: scheduler configuration
 * @return 1 if batch mode, 0 if interactive, -1 on error
 */
int ui_parse_args(int argc, char *argv[], char **scenario_file,
                  scheduling_algorithm_t *alg, SchedulerConfig *config);

/**
 * @brief Print usage information
 * 
 * @param program_name Name of the program (argv[0])
 */
void ui_print_usage(const char *program_name);

/**
 * @brief Clear input buffer
 */
void ui_clear_input(void);

/**
 * @brief Read integer from user with validation
 * 
 * @param prompt Prompt to display
 * @param min Minimum valid value
 * @param max Maximum valid value
 * @param result Output: read value
 * @return 1 on success, 0 on failure
 */
int ui_read_int(const char *prompt, int min, int max, int *result);

#endif /* UI_H */
