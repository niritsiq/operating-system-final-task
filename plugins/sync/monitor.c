#include "monitor.h"
#include <string.h>
#include <stdio.h>
#include <errno.h>

// monitor.c - Implementation of a simple monitor for thread signaling in the consumer-producer queue system.
// This module provides a lightweight mechanism for one or more threads to wait for a signal from another thread.
// It is used to notify when the queue is fully drained after shutdown, allowing for clean pipeline termination.

// Each monitor contains a mutex, a condition variable, and a boolean flag to "remember" signals.
// The flag ensures that signals are not lost if no thread is waiting at the time of signaling.

int monitor_init(monitor_t *monitor)
{
    // Initializes the monitor structure, including mutex and condition variable.
    // Returns 0 on success, -1 on failure (e.g., allocation or argument error).
    if (NULL == monitor) {
        return -1;
    }

    // Zero out the monitor structure to ensure all fields are initialized.
    memset(monitor, 0, sizeof(monitor_t));

    int mutex_init_ret;
    mutex_init_ret = pthread_mutex_init(&monitor->mutex, NULL);
    if (mutex_init_ret != 0) {
        // Failed to initialize mutex
        fprintf(stderr, "[ERROR][monitor_init] - pthread_mutex_init: %s\n", strerror(mutex_init_ret));
        return -1;
    }

    int cond_init_ret = pthread_cond_init(&monitor->condition, NULL);
    if (cond_init_ret != 0) {
        // If condition variable fails, clean up mutex
        fprintf(stderr, "[ERROR][monitor_init] - pthread_cond_init: %s\n", strerror(cond_init_ret));
        int destroy_ret = pthread_mutex_destroy(&monitor->mutex);
        if (destroy_ret != 0) {
            fprintf(stderr, "[ERROR][monitor_init] - pthread_mutex_destroy after cond init failure: %s\n", strerror(destroy_ret));
        }
        return -1;
    }

    monitor->signaled = 0; // Not signaled initially
    return 0;
}

// Waits for the monitor to be signaled. Blocks the calling thread until signaled is set.
// Returns 0 on success, -1 if monitor is NULL.
int monitor_wait(monitor_t *monitor)
{
    if (NULL == monitor) {
        return -1;
    }

    int lock_ret = pthread_mutex_lock(&monitor->mutex);
    if (lock_ret != 0) {
        fprintf(stderr, "[ERROR][monitor_wait] - pthread_mutex_lock: %s\n", strerror(lock_ret));
        return -1;
    }
    // Wait until signaled flag is set by another thread
    while (!monitor->signaled) {
        int wait_ret = pthread_cond_wait(&monitor->condition, &monitor->mutex);
        if (wait_ret != 0) {
            fprintf(stderr, "[ERROR][monitor_wait] - pthread_cond_wait: %s\n", strerror(wait_ret));
            /* try to unlock before returning */
            int unlock_ret = pthread_mutex_unlock(&monitor->mutex);
            if (unlock_ret != 0) {
                fprintf(stderr, "[ERROR][monitor_wait] - pthread_mutex_unlock after wait failure: %s\n", strerror(unlock_ret));
            }
            return -1;
        }
    }
    int unlock_ret = pthread_mutex_unlock(&monitor->mutex);
    if (unlock_ret != 0) {
        fprintf(stderr, "[ERROR][monitor_wait] - pthread_mutex_unlock: %s\n", strerror(unlock_ret));
        return -1;
    }
    return 0;
}

// Signals the monitor, waking up all waiting threads and setting the signaled flag.
// Returns 0 on success, -1 if monitor is NULL.
int monitor_signal(monitor_t *monitor)
{
    if (NULL == monitor) {
        return -1;
    }

    int lock_ret = pthread_mutex_lock(&monitor->mutex);
    if (lock_ret != 0) {
        fprintf(stderr, "[ERROR][monitor_signal] - pthread_mutex_lock: %s\n", strerror(lock_ret));
        return -1;
    }

    monitor->signaled = 1; // Set the flag so future waiters don't block

    int broadcast_ret = pthread_cond_broadcast(&monitor->condition); // Wake up all waiting threads
    if (broadcast_ret != 0) {
        fprintf(stderr, "[ERROR][monitor_signal] - pthread_cond_broadcast: %s\n", strerror(broadcast_ret));
        /* continue to attempt unlock */
    }

    int unlock_ret = pthread_mutex_unlock(&monitor->mutex);
    if (unlock_ret != 0) {
        fprintf(stderr, "[ERROR][monitor_signal] - pthread_mutex_unlock: %s\n", strerror(unlock_ret));
        return -1;
    }
    return 0;
}

// Resets the monitor's signaled flag to 0. Does not affect waiting threads.
// Returns 0 on success, -1 if monitor is NULL.
int monitor_reset(monitor_t *monitor)
{
    if (NULL == monitor) {
        return -1;
    }

    int lock_ret = pthread_mutex_lock(&monitor->mutex);
    if (lock_ret != 0) {
        fprintf(stderr, "[ERROR][monitor_reset] - pthread_mutex_lock: %s\n", strerror(lock_ret));
        return -1;
    }

    monitor->signaled = 0;

    int unlock_ret = pthread_mutex_unlock(&monitor->mutex);
    if (unlock_ret != 0) {
        fprintf(stderr, "[ERROR][monitor_reset] - pthread_mutex_unlock: %s\n", strerror(unlock_ret));
        return -1;
    }
    return 0;
}

// Destroys the monitor, cleaning up all resources (mutex, condition variable).
// Resets the structure to zero. Returns 0 on success, -1 if monitor is NULL.
int monitor_destroy(monitor_t *monitor)
{
    if (NULL == monitor) {
        return -1;
    }

    int cond_destroy_ret = pthread_cond_destroy(&monitor->condition);
    if (cond_destroy_ret != 0) {
        fprintf(stderr, "[ERROR][monitor_destroy] - pthread_cond_destroy: %s\n", strerror(cond_destroy_ret));
        /* continue attempt to destroy mutex */
    }

    int mutex_destroy_ret = pthread_mutex_destroy(&monitor->mutex);
    if (mutex_destroy_ret != 0) {
        fprintf(stderr, "[ERROR][monitor_destroy] - pthread_mutex_destroy: %s\n", strerror(mutex_destroy_ret));
        /* still reset structure */
    }

    // Reset structure to prevent accidental reuse
    memset(monitor, 0, sizeof(monitor_t));
    return 0;
}
