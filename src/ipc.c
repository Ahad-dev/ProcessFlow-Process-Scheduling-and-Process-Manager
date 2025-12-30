/**
 * @file ipc.c
 * @brief Inter-Process Communication implementation
 */

#include "ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

#if ENABLE_MESSAGE_QUEUE
#include <mqueue.h>
#endif

/* Track created resources for cleanup */
#define MAX_TRACKED_RESOURCES 32

static struct {
    char shm_names[MAX_TRACKED_RESOURCES][64];
    char sem_names[MAX_TRACKED_RESOURCES][64];
    int shm_count;
    int sem_count;
} ipc_resources = {0};

/* Helper to add resource name to tracking */
static void track_shm(const char *name) {
    if (ipc_resources.shm_count < MAX_TRACKED_RESOURCES) {
        strncpy(ipc_resources.shm_names[ipc_resources.shm_count], 
                name, 63);
        ipc_resources.shm_names[ipc_resources.shm_count][63] = '\0';
        ipc_resources.shm_count++;
    }
}

static void track_sem(const char *name) {
    if (ipc_resources.sem_count < MAX_TRACKED_RESOURCES) {
        strncpy(ipc_resources.sem_names[ipc_resources.sem_count], 
                name, 63);
        ipc_resources.sem_names[ipc_resources.sem_count][63] = '\0';
        ipc_resources.sem_count++;
    }
}

int ipc_init_shared(const char *name, size_t bytes) {
    if (name == NULL || bytes == 0) {
        return -1;
    }
    
    /* Try to unlink first in case of previous unclean exit */
    shm_unlink(name);
    
    /* Create shared memory object */
    int fd = shm_open(name, O_CREAT | O_RDWR | O_EXCL, 0666);
    if (fd < 0) {
        /* Try without O_EXCL if it already exists */
        fd = shm_open(name, O_CREAT | O_RDWR, 0666);
        if (fd < 0) {
            perror("shm_open");
            return -1;
        }
    }
    
    /* Set size of shared memory */
    if (ftruncate(fd, bytes) < 0) {
        perror("ftruncate");
        close(fd);
        shm_unlink(name);
        return -1;
    }
    
    /* Track for cleanup */
    track_shm(name);
    
    return fd;
}

void *ipc_map_shared(const char *name, size_t bytes) {
    if (name == NULL || bytes == 0) {
        return NULL;
    }
    
    /* Open shared memory (creating if needed) */
    int fd = shm_open(name, O_CREAT | O_RDWR, 0666);
    if (fd < 0) {
        perror("shm_open");
        return NULL;
    }
    
    /* Set size */
    if (ftruncate(fd, bytes) < 0) {
        perror("ftruncate");
        close(fd);
        return NULL;
    }
    
    /* Map into address space */
    void *addr = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    
    if (addr == MAP_FAILED) {
        perror("mmap");
        return NULL;
    }
    
    track_shm(name);
    
    return addr;
}

void *ipc_map_shared_existing(const char *name, size_t bytes) {
    if (name == NULL || bytes == 0) {
        return NULL;
    }
    
    /* Open existing shared memory (don't create) */
    int fd = shm_open(name, O_RDWR, 0666);
    if (fd < 0) {
        perror("shm_open (existing)");
        return NULL;
    }
    
    /* Map into address space */
    void *addr = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    
    if (addr == MAP_FAILED) {
        perror("mmap");
        return NULL;
    }
    
    return addr;
}

int ipc_unmap_shared(void *addr, size_t bytes) {
    if (addr == NULL || bytes == 0) {
        return -1;
    }
    
    return munmap(addr, bytes);
}

int ipc_unlink_shared(const char *name) {
    if (name == NULL) {
        return -1;
    }
    
    return shm_unlink(name);
}

sem_t *ipc_sem_create(const char *name, unsigned int initial_value) {
    if (name == NULL) {
        return SEM_FAILED;
    }
    
    /* Try to unlink first in case of previous unclean exit */
    sem_unlink(name);
    
    /* Create named semaphore */
    sem_t *sem = sem_open(name, O_CREAT | O_EXCL, 0666, initial_value);
    if (sem == SEM_FAILED) {
        /* Try without O_EXCL if it already exists */
        sem = sem_open(name, O_CREAT, 0666, initial_value);
        if (sem == SEM_FAILED) {
            perror("sem_open");
            return SEM_FAILED;
        }
    }
    
    track_sem(name);
    
    return sem;
}

sem_t *ipc_sem_open(const char *name) {
    if (name == NULL) {
        return SEM_FAILED;
    }
    
    return sem_open(name, 0);
}

int ipc_sem_close(sem_t *sem) {
    if (sem == NULL || sem == SEM_FAILED) {
        return -1;
    }
    
    return sem_close(sem);
}

int ipc_sem_unlink(const char *name) {
    if (name == NULL) {
        return -1;
    }
    
    return sem_unlink(name);
}

int ipc_sem_wait(sem_t *sem) {
    if (sem == NULL || sem == SEM_FAILED) {
        return -1;
    }
    
    return sem_wait(sem);
}

int ipc_sem_post(sem_t *sem) {
    if (sem == NULL || sem == SEM_FAILED) {
        return -1;
    }
    
    return sem_post(sem);
}

#if ENABLE_MESSAGE_QUEUE
int ipc_mq_init(const char *name) {
    if (name == NULL) {
        return -1;
    }
    
    /* Message queue attributes */
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = IPC_MQ_MAX_MSG;
    attr.mq_msgsize = IPC_MQ_MSG_SIZE;
    attr.mq_curmsgs = 0;
    
    /* Try to unlink first */
    mq_unlink(name);
    
    /* Create message queue */
    mqd_t mqd = mq_open(name, O_CREAT | O_RDWR, 0666, &attr);
    if (mqd == (mqd_t)-1) {
        perror("mq_open");
        return -1;
    }
    
    return (int)mqd;
}

int ipc_mq_open(const char *name) {
    if (name == NULL) {
        return -1;
    }
    
    mqd_t mqd = mq_open(name, O_RDWR);
    if (mqd == (mqd_t)-1) {
        perror("mq_open");
        return -1;
    }
    
    return (int)mqd;
}

int ipc_mq_send(int mqd, const IPCMessage *msg) {
    if (mqd < 0 || msg == NULL) {
        return -1;
    }
    
    if (mq_send((mqd_t)mqd, (const char *)msg, sizeof(IPCMessage), 0) < 0) {
        perror("mq_send");
        return -1;
    }
    
    return 0;
}

int ipc_mq_receive(int mqd, IPCMessage *msg) {
    if (mqd < 0 || msg == NULL) {
        return -1;
    }
    
    char buffer[IPC_MQ_MSG_SIZE];
    ssize_t bytes = mq_receive((mqd_t)mqd, buffer, IPC_MQ_MSG_SIZE, NULL);
    if (bytes < 0) {
        perror("mq_receive");
        return -1;
    }
    
    memcpy(msg, buffer, sizeof(IPCMessage));
    return 0;
}

int ipc_mq_close(int mqd) {
    if (mqd < 0) {
        return -1;
    }
    
    return mq_close((mqd_t)mqd);
}

int ipc_mq_unlink(const char *name) {
    if (name == NULL) {
        return -1;
    }
    
    return mq_unlink(name);
}
#endif /* ENABLE_MESSAGE_QUEUE */

void ipc_cleanup_all(void) {
    /* Clean up all tracked shared memory segments */
    for (int i = 0; i < ipc_resources.shm_count; i++) {
        shm_unlink(ipc_resources.shm_names[i]);
    }
    ipc_resources.shm_count = 0;
    
    /* Clean up all tracked semaphores */
    for (int i = 0; i < ipc_resources.sem_count; i++) {
        sem_unlink(ipc_resources.sem_names[i]);
    }
    ipc_resources.sem_count = 0;
    
#if ENABLE_MESSAGE_QUEUE
    /* Clean up message queue */
    mq_unlink(IPC_MQ_NAME);
#endif
}
