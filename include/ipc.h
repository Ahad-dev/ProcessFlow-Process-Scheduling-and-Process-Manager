/**
 * @file ipc.h
 * @brief Inter-Process Communication utilities
 * 
 * Provides POSIX shared memory and message queue functionality for
 * communication between parent and child processes.
 * 
 * Features:
 * - POSIX shared memory for process table sharing
 * - Named semaphores for cross-process synchronization
 * - Optional POSIX message queues for control messages
 */

#ifndef IPC_H
#define IPC_H

#include <stddef.h>
#include <semaphore.h>

/* Shared memory names */
#define IPC_SHM_NAME "/cpu_sched_shm"
#define IPC_SEM_NAME "/cpu_sched_sem"

/* Message queue configuration (compile-time option) */
#ifndef ENABLE_MESSAGE_QUEUE
#define ENABLE_MESSAGE_QUEUE 0
#endif

#if ENABLE_MESSAGE_QUEUE
#define IPC_MQ_NAME "/cpu_sched_mq"
#define IPC_MQ_MAX_MSG 10
#define IPC_MQ_MSG_SIZE 256

/* Message types for control messages */
typedef enum {
    MSG_PROCESS_START,    /* Signal process to start */
    MSG_PROCESS_STOP,     /* Signal process to stop/preempt */
    MSG_PROCESS_DONE,     /* Process completed notification */
    MSG_SHUTDOWN          /* Shutdown signal */
} ipc_msg_type_t;

/**
 * @struct IPCMessage
 * @brief Control message structure for message queues
 */
typedef struct {
    ipc_msg_type_t type;  /* Message type */
    int process_id;       /* Target process ID */
    int data;             /* Additional data (e.g., time quantum) */
} IPCMessage;
#endif /* ENABLE_MESSAGE_QUEUE */

/**
 * @brief Initialize shared memory segment
 * 
 * Creates or opens a POSIX shared memory object.
 * 
 * @param name Name of the shared memory segment
 * @param bytes Size in bytes
 * @return File descriptor on success, -1 on failure
 */
int ipc_init_shared(const char *name, size_t bytes);

/**
 * @brief Map shared memory into process address space
 * 
 * @param name Name of the shared memory segment
 * @param bytes Size to map
 * @return Pointer to mapped memory, NULL on failure
 */
void *ipc_map_shared(const char *name, size_t bytes);

/**
 * @brief Map existing shared memory (for child processes)
 * 
 * Opens existing shared memory without creating.
 * 
 * @param name Name of the shared memory segment
 * @param bytes Size to map
 * @return Pointer to mapped memory, NULL on failure
 */
void *ipc_map_shared_existing(const char *name, size_t bytes);

/**
 * @brief Unmap shared memory
 * 
 * @param addr Mapped address
 * @param bytes Size that was mapped
 * @return 0 on success, -1 on failure
 */
int ipc_unmap_shared(void *addr, size_t bytes);

/**
 * @brief Unlink (delete) shared memory segment
 * 
 * @param name Name of the shared memory segment
 * @return 0 on success, -1 on failure
 */
int ipc_unlink_shared(const char *name);

/**
 * @brief Create or open a named semaphore
 * 
 * @param name Semaphore name (should start with /)
 * @param initial_value Initial semaphore value
 * @return Pointer to semaphore, SEM_FAILED on failure
 */
sem_t *ipc_sem_create(const char *name, unsigned int initial_value);

/**
 * @brief Open existing named semaphore
 * 
 * @param name Semaphore name
 * @return Pointer to semaphore, SEM_FAILED on failure
 */
sem_t *ipc_sem_open(const char *name);

/**
 * @brief Close a named semaphore
 * 
 * @param sem Semaphore pointer
 * @return 0 on success, -1 on failure
 */
int ipc_sem_close(sem_t *sem);

/**
 * @brief Unlink (delete) a named semaphore
 * 
 * @param name Semaphore name
 * @return 0 on success, -1 on failure
 */
int ipc_sem_unlink(const char *name);

/**
 * @brief Wait on semaphore (decrement)
 * 
 * @param sem Semaphore pointer
 * @return 0 on success, -1 on failure
 */
int ipc_sem_wait(sem_t *sem);

/**
 * @brief Post to semaphore (increment)
 * 
 * @param sem Semaphore pointer
 * @return 0 on success, -1 on failure
 */
int ipc_sem_post(sem_t *sem);

#if ENABLE_MESSAGE_QUEUE
/**
 * @brief Initialize message queue
 * 
 * @param name Message queue name
 * @return Message queue descriptor, -1 on failure
 */
int ipc_mq_init(const char *name);

/**
 * @brief Open existing message queue
 * 
 * @param name Message queue name
 * @return Message queue descriptor, -1 on failure
 */
int ipc_mq_open(const char *name);

/**
 * @brief Send a message
 * 
 * @param mqd Message queue descriptor
 * @param msg Message to send
 * @return 0 on success, -1 on failure
 */
int ipc_mq_send(int mqd, const IPCMessage *msg);

/**
 * @brief Receive a message
 * 
 * @param mqd Message queue descriptor
 * @param msg Buffer for received message
 * @return 0 on success, -1 on failure
 */
int ipc_mq_receive(int mqd, IPCMessage *msg);

/**
 * @brief Close message queue
 * 
 * @param mqd Message queue descriptor
 * @return 0 on success, -1 on failure
 */
int ipc_mq_close(int mqd);

/**
 * @brief Unlink message queue
 * 
 * @param name Message queue name
 * @return 0 on success, -1 on failure
 */
int ipc_mq_unlink(const char *name);
#endif /* ENABLE_MESSAGE_QUEUE */

/**
 * @brief Cleanup all IPC resources
 * 
 * Unlinks all shared memory and semaphores created by this module.
 * Should be called at program exit.
 */
void ipc_cleanup_all(void);

#endif /* IPC_H */
