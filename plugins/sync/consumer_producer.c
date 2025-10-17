#include "consumer_producer.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

/**
 * Initialize the consumer-producer queue
 */
const char *consumer_producer_init(consumer_producer_t *queue, int capacity)
{
    // Validate input parameters
    if (NULL == queue) {
        return "Queue pointer cannot be NULL";
    }
    
    if (capacity <= 0) {
        return "Capacity must be positive";
    }

    // Allocate memory for the circular buffer
    queue->items = (char **)malloc(capacity * sizeof(char *));
    if (NULL == queue->items) {
        return "Memory allocation failed for queue buffer";
    }

    // Initialize queue state
    queue->capacity = capacity;
    queue->count = 0;
    queue->head = 0;
    queue->tail = 0;
    queue->flag = false;

    // Initialize mutex
    int mutex_init_ret = pthread_mutex_init(&queue->mutex, NULL);
    if (mutex_init_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_init] - pthread_mutex_init: %s\n", strerror(mutex_init_ret));
        free(queue->items);
        return "Failed to initialize mutex";
    }

    // Initialize condition variables
    int not_full_init_ret = pthread_cond_init(&queue->not_full, NULL);
    if (not_full_init_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_init] - pthread_cond_init not_full: %s\n", strerror(not_full_init_ret));
        int destroy_mutex_ret = pthread_mutex_destroy(&queue->mutex);
        if (destroy_mutex_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_init] - pthread_mutex_destroy after not_full failure: %s\n", strerror(destroy_mutex_ret));
        }
        free(queue->items);
        return "Failed to initialize not_full condition variable";
    }

    int not_empty_init_ret = pthread_cond_init(&queue->not_empty, NULL);
    if (not_empty_init_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_init] - pthread_cond_init not_empty: %s\n", strerror(not_empty_init_ret));
        int destroy_not_full_ret = pthread_cond_destroy(&queue->not_full);
        if (destroy_not_full_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_init] - pthread_cond_destroy not_full after not_empty failure: %s\n", strerror(destroy_not_full_ret));
        }
        int destroy_mutex_ret = pthread_mutex_destroy(&queue->mutex);
        if (destroy_mutex_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_init] - pthread_mutex_destroy after not_empty failure: %s\n", strerror(destroy_mutex_ret));
        }
        free(queue->items);
        return "Failed to initialize not_empty condition variable";
    }

    // Initialize the finished monitor
    int monitor_init_ret = monitor_init(&queue->finished_monitor);
    if (monitor_init_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_init] - monitor_init failed\n");
        int destroy_not_empty_ret = pthread_cond_destroy(&queue->not_empty);
        if (destroy_not_empty_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_init] - pthread_cond_destroy not_empty after monitor_init failure: %s\n", strerror(destroy_not_empty_ret));
        }
        int destroy_not_full_ret = pthread_cond_destroy(&queue->not_full);
        if (destroy_not_full_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_init] - pthread_cond_destroy not_full after monitor_init failure: %s\n", strerror(destroy_not_full_ret));
        }
        int destroy_mutex_ret = pthread_mutex_destroy(&queue->mutex);
        if (destroy_mutex_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_init] - pthread_mutex_destroy after monitor_init failure: %s\n", strerror(destroy_mutex_ret));
        }
        free(queue->items);
        return "Failed to initialize finished monitor";
    }

    return NULL; // Success if no errors
}

/**
 * Clean up queue resources
 */
void consumer_producer_destroy(consumer_producer_t *queue)
{
    // Validate input
    if (NULL == queue) {
        return;
    }

    // Enter critical section to safely free remaining items
    int lock_ret = pthread_mutex_lock(&queue->mutex);
    if (lock_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_destroy] - pthread_mutex_lock: %s\n", strerror(lock_ret));
        /* Attempt best-effort cleanup of synchronization objects */
        monitor_destroy(&queue->finished_monitor);
        pthread_cond_destroy(&queue->not_empty);
        pthread_cond_destroy(&queue->not_full);
        pthread_mutex_destroy(&queue->mutex);
        free(queue->items);
        memset(queue, 0, sizeof(consumer_producer_t));
        return;
    }

    // Free all remaining items in the circular buffer
    while (queue->count > 0) {
        free(queue->items[queue->head]);
        queue->head = (queue->head + 1) % queue->capacity;
        queue->count--;
    }

    // Exit critical section before destroying synchronization primitives
    int unlock_ret = pthread_mutex_unlock(&queue->mutex);
    if (unlock_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_destroy] - pthread_mutex_unlock: %s\n", strerror(unlock_ret));
        /* continue cleanup anyway */
    }

    // Destroy synchronization objects in reverse order of creation
    int monitor_destroy_ret = monitor_destroy(&queue->finished_monitor);
    if (monitor_destroy_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_destroy] - monitor_destroy failed\n");
    }

    int destroy_not_empty_ret = pthread_cond_destroy(&queue->not_empty);
    if (destroy_not_empty_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_destroy] - pthread_cond_destroy not_empty: %s\n", strerror(destroy_not_empty_ret));
    }

    int destroy_not_full_ret = pthread_cond_destroy(&queue->not_full);
    if (destroy_not_full_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_destroy] - pthread_cond_destroy not_full: %s\n", strerror(destroy_not_full_ret));
    }

    int destroy_mutex_ret = pthread_mutex_destroy(&queue->mutex);
    if (destroy_mutex_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_destroy] - pthread_mutex_destroy: %s\n", strerror(destroy_mutex_ret));
    }

    // Free the buffer
    free(queue->items);

    // Zero out the structure for safety
    memset(queue, 0, sizeof(consumer_producer_t));
}

/**
 * Add item to queue (producer operation)
 */
const char *consumer_producer_put(consumer_producer_t *queue, const char *item)
{
    // Validate inputs
    if (NULL == queue) {
        return "Queue pointer cannot be NULL";
    }
    
    if (NULL == item) {
        return "Item cannot be NULL";
    }

    // Enter critical section
    int lock_ret = pthread_mutex_lock(&queue->mutex);
    if (lock_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_put] - pthread_mutex_lock: %s\n", strerror(lock_ret));
        return "Internal mutex lock failure";
    }

    // Wait while queue is full and not shutdown
    while (queue->count >= queue->capacity && !queue->flag) {
        int wait_ret = pthread_cond_wait(&queue->not_full, &queue->mutex);
        if (wait_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_put] - pthread_cond_wait not_full: %s\n", strerror(wait_ret));
            int unlock_ret = pthread_mutex_unlock(&queue->mutex);
            if (unlock_ret != 0) {
                fprintf(stderr, "[ERROR][consumer_producer_put] - pthread_mutex_unlock after cond_wait failure: %s\n", strerror(unlock_ret));
            }
            return "Internal cond wait failure";
        }
    }

    // Check if flag was signaled while waiting
    if (queue->flag) {
        int unlock_ret = pthread_mutex_unlock(&queue->mutex);
        if (unlock_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_put] - pthread_mutex_unlock on flag path: %s\n", strerror(unlock_ret));
        }
        return "Queue flag - no more items accepted";
    }

    // Create a copy of the item (take ownership)
    char *item_copy = strdup(item);
    if (NULL == item_copy) {
        int unlock_ret = pthread_mutex_unlock(&queue->mutex);
        if (unlock_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_put] - pthread_mutex_unlock after strdup failure: %s\n", strerror(unlock_ret));
        }
        return "Failed to duplicate item string";
    }

    // Insert item into circular buffer
    queue->items[queue->tail] = item_copy;
    queue->tail = (queue->tail + 1) % queue->capacity;
    queue->count++;

    // Wake up one waiting consumer
    int signal_not_empty_ret = pthread_cond_signal(&queue->not_empty);
    if (signal_not_empty_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_put] - pthread_cond_signal not_empty: %s\n", strerror(signal_not_empty_ret));
        /* continue to unlock and return success for caller semantics */
    }

    // Exit critical section
    int unlock_ret = pthread_mutex_unlock(&queue->mutex);
    if (unlock_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_put] - pthread_mutex_unlock: %s\n", strerror(unlock_ret));
        return "Internal mutex unlock failure";
    }

    return NULL; // Success
}

/**
 * Remove item from queue (consumer operation)
 */
char *consumer_producer_get(consumer_producer_t *queue)
{
    // Validate input
    if (NULL == queue) {
        return NULL;
    }

    // Enter critical section
    int lock_ret = pthread_mutex_lock(&queue->mutex);
    if (lock_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_get] - pthread_mutex_lock: %s\n", strerror(lock_ret));
        return NULL;
    }

    // Wait while queue is empty and producers might still add items
    while (queue->count == 0 && !queue->flag) {
        int wait_ret = pthread_cond_wait(&queue->not_empty, &queue->mutex);
        if (wait_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_get] - pthread_cond_wait not_empty: %s\n", strerror(wait_ret));
            int unlock_ret = pthread_mutex_unlock(&queue->mutex);
            if (unlock_ret != 0) {
                fprintf(stderr, "[ERROR][consumer_producer_get] - pthread_mutex_unlock after cond_wait failure: %s\n", strerror(unlock_ret));
            }
            return NULL;
        }
    }

    // If queue is empty and flag was signaled, return NULL (end of stream)
    if (queue->count == 0 && queue->flag) {
        int unlock_ret = pthread_mutex_unlock(&queue->mutex);
        if (unlock_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_get] - pthread_mutex_unlock on empty-flag path: %s\n", strerror(unlock_ret));
        }
        return NULL;
    }

    // Retrieve item from circular buffer
    char *item = queue->items[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;
    queue->count--;


    // Wake up one waiting producer
    int signal_not_full_ret = pthread_cond_signal(&queue->not_full);
    if (signal_not_full_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_get] - pthread_cond_signal not_full: %s\n", strerror(signal_not_full_ret));
        /* continue */
    }

    // Check if queue drained after shutdown
    bool queue_drained = (queue->count == 0 && queue->flag);

    // Exit critical section
    int unlock_ret = pthread_mutex_unlock(&queue->mutex);
    if (unlock_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_get] - pthread_mutex_unlock: %s\n", strerror(unlock_ret));
        /* still attempt to signal monitor if needed */
    }

    // Signal finished monitor if fully drained
    if (queue_drained) {
        int monitor_signal_ret = monitor_signal(&queue->finished_monitor);
        if (monitor_signal_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_get] - monitor_signal failed\n");
        }
    }

    return item;
}

/**
 * Close queue for further writes
 */
void consumer_producer_signal_finished(consumer_producer_t *queue)
{
    // Validate input
    if (NULL == queue) {
        return;
    }

    // Enter critical section
    int lock_ret = pthread_mutex_lock(&queue->mutex);
    if (lock_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_signal_finished] - pthread_mutex_lock: %s\n", strerror(lock_ret));
        return;
    }

    // Set shutdown flag
    queue->flag = true;

    // Check if already drained
    bool already_drained = (queue->count == 0);

    // Exit critical section
    int unlock_ret = pthread_mutex_unlock(&queue->mutex);
    if (unlock_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_signal_finished] - pthread_mutex_unlock: %s\n", strerror(unlock_ret));
        /* continue to notify threads */
    }

    // Wake up all blocked threads
    int broadcast_not_empty_ret = pthread_cond_broadcast(&queue->not_empty);
    if (broadcast_not_empty_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_signal_finished] - pthread_cond_broadcast not_empty: %s\n", strerror(broadcast_not_empty_ret));
    }
    int broadcast_not_full_ret = pthread_cond_broadcast(&queue->not_full);
    if (broadcast_not_full_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_signal_finished] - pthread_cond_broadcast not_full: %s\n", strerror(broadcast_not_full_ret));
    }

    // If already empty, signal finished immediately
    if (already_drained) {
        int monitor_signal_ret = monitor_signal(&queue->finished_monitor);
        if (monitor_signal_ret != 0) {
            fprintf(stderr, "[ERROR][consumer_producer_signal_finished] - monitor_signal failed\n");
        }
    }
}

/**
 * Block until queue is closed and fully drained
 */
int consumer_producer_wait_finished(consumer_producer_t *queue)
{
    // Validate input
    if (NULL == queue) {
        return -1;
    }

    // Wait on the finished monitor
    // The monitor will be signaled when shutdown=true AND count=0
    int wait_ret = monitor_wait(&queue->finished_monitor);
    if (wait_ret != 0) {
        fprintf(stderr, "[ERROR][consumer_producer_wait_finished] - monitor_wait failed\n");
    }
    return wait_ret;
}

