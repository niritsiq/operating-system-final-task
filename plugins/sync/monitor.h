#ifndef MONITOR_H
#define MONITOR_H

#include <pthread.h>

/**
 * Monitor structure for synchronization
 * Provides signal/wait functionality similar to condition variables
 */
typedef struct {
    pthread_mutex_t mutex;      // Mutex for thread safety
    pthread_cond_t condition;   // Condition variable for waiting
    int signaled;               // Flag indicating if signal was sent
} monitor_t;

/**
 * Initialize the monitor
 * @param monitor Pointer to the monitor structure
 * @return 0 on success, -1 on failure
 */
int monitor_init(monitor_t *monitor);

/**
 * Wait for a signal on the monitor
 * @param monitor Pointer to the monitor structure
 * @return 0 on success, -1 on failure
 */
int monitor_wait(monitor_t *monitor);

/**
 * Signal the monitor (wake up waiting threads)
 * @param monitor Pointer to the monitor structure
 * @return 0 on success, -1 on failure
 */
int monitor_signal(monitor_t *monitor);

/**
 * Reset the monitor to unsignaled state
 * @param monitor Pointer to the monitor structure
 * @return 0 on success, -1 on failure
 */
int monitor_reset(monitor_t *monitor);

/**
 * Destroy the monitor and free resources
 * @param monitor Pointer to the monitor structure
 * @return 0 on success, -1 on failure
 */
int monitor_destroy(monitor_t *monitor);

#endif // MONITOR_H
