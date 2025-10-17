#ifndef CONSUMER_PRODUCER_H
#define CONSUMER_PRODUCER_H

#include <pthread.h>
#include <stdbool.h>
#include "monitor.h"

/*
 * consumer_producer.h - Multi-threaded string queue implementation
 * 
 * This module provides a thread-safe queue designed for string processing pipelines.
 * Key characteristics:
 * - Ring buffer storage with fixed capacity
 * - Blocking enqueue/dequeue operations
 * - Clean shutdown protocol with drain detection
 * - Memory ownership transfer between threads
 */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Thread-safe queue structure for string pipeline communication
 */
typedef struct {
    // Core ring buffer components (all access requires mutex)
    char **items;     // Storage array for string pointers (dynamically allocated strings)
    int capacity;     // Fixed maximum size of the queue
    int count;        // Number of items currently stored
    int head;         // Position of next item to retrieve
    int tail;         // Position where next item will be stored
    bool flag;    // Flag indicating no new items will be accepted

    // Thread synchronization mechanisms
    pthread_mutex_t mutex;       // Protects all queue state modifications
    pthread_cond_t not_full;     // Wakes producers when space becomes available
    pthread_cond_t not_empty;    // Wakes consumers when items become available

    // Shutdown coordination monitor - allows waiting for complete queue drainage
    monitor_t finished_monitor;
} consumer_producer_t;

/*
 * Sets up a queue structure with the specified capacity.
 * All synchronization primitives are initialized and ready for use.
 * 
 * Arguments: queue - pointer to uninitialized structure, capacity - maximum items (must be positive)
 * Returns: NULL if successful, descriptive error message on failure
 */
const char *consumer_producer_init(consumer_producer_t *queue, int capacity);

/*
 * Inserts a string into the queue (producer-side operation).
 * The queue takes ownership of the string and will manage its memory.
 * This call blocks when the queue reaches capacity until space is available.
 * 
 * Arguments: queue - initialized queue structure, item - string to insert (must be heap-allocated)
 * Returns: NULL on successful insertion, error message if queue is shut down or other failure
 */
const char *consumer_producer_put(consumer_producer_t *queue, const char *item);

/*
 * Retrieves and removes a string from the queue (consumer-side operation).
 * Blocks when queue is empty until data arrives or shutdown is signaled.
 * 
 * Arguments: queue - initialized queue structure
 * Returns: string pointer (caller must free), or NULL when queue is closed and empty
 */
char *consumer_producer_get(consumer_producer_t *queue);

/*
 * Marks the queue as closed for new insertions.
 * All waiting consumers are notified, and subsequent put operations will be rejected.
 * 
 * Arguments: queue - initialized queue structure
 */
void consumer_producer_signal_finished(consumer_producer_t *queue);

/*
 * Waits until the queue is both closed and completely empty.
 * Used for synchronizing shutdown sequences between multiple threads.
 * 
 * Arguments: queue - initialized queue structure
 * Returns: 0 when queue is fully drained, non-zero on error
 */
int consumer_producer_wait_finished(consumer_producer_t *queue);

/*
 * Releases all resources associated with the queue.
 * Must be called only after all threads have finished using the queue.
 * Any remaining strings in the queue will be automatically freed.
 * 
 * Arguments: queue - initialized queue structure
 */
void consumer_producer_destroy(consumer_producer_t *queue);

#ifdef __cplusplus
}
#endif

#endif // CONSUMER_PRODUCER_H