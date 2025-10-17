#ifndef PLUGIN_COMMON_H
#define PLUGIN_COMMON_H

#include <pthread.h>
#include "sync/consumer_producer.h"

/**
 * Thread-safe output synchronization for plugin debugging and logging
 * 
 * These functions provide exclusive access to stdout to prevent garbled output
 * when multiple plugin threads attempt to write simultaneously. Uses POSIX
 * flockfile/funlockfile for cross-platform compatibility and proper stdio locking.
 * 
 * Usage pattern:
 *   lock_stdout();
 *   printf("Debug message");
 *   fflush(stdout);
 *   unlock_stdout();
 */
void lock_stdout(void);
void unlock_stdout(void);

/**
 * Plugin runtime context - encapsulates all state for a single plugin instance
 * 
 * This structure holds everything needed for a plugin to operate within the pipeline:
 * - Identity and processing logic
 * - Input queue for receiving work items
 * - Background thread for asynchronous processing
 * - Callbacks for pipeline coordination and data flow
 * 
 * Memory Model:
 * - Dynamically allocated during plugin initialization
 * - Embedded queue simplifies memory management (no separate allocation)
 * - Supports multiple instances of the same plugin type
 * - Cleaned up during plugin finalization
 * 
 * Threading Model:
 * - Main thread handles lifecycle and coordination
 * - Consumer thread processes queued items in background
 * - Thread-safe operations protect shared state
 */
typedef struct {
    const char* name;                                 // Plugin identifier (points to static string)
    consumer_producer_t queue;                        // Thread-safe input queue (embedded structure)
    pthread_t consumer_thread;                        // Background processing thread handle
    const char* (*next_place_work)(const char*);      // Callback to forward items to next plugin
    const char* (*next_wait_finished)(void);          // Callback to wait for downstream completion
    const char* (*process_function)(const char*);     // Plugin's transformation function
} plugin_context_t;

/**
 * Background processing thread entry point - the core of plugin operation
 * 
 * This function implements the main event loop for each plugin, running in its own
 * thread to process work items asynchronously. Responsibilities include:
 * - Continuous processing of queued input items
 * - Application of plugin-specific transformations
 * - Memory management for input and output strings
 * - Pipeline shutdown coordination via <END> signal handling
 * - Error recovery and graceful thread termination
 * 
 * The thread blocks on queue operations and processes items until shutdown,
 * ensuring orderly pipeline termination through downstream coordination.
 * 
 * @param arg Pointer to plugin_context_t containing plugin state and configuration
 * @return NULL (standard pthread return value)
 */
void* plugin_consumer_thread(void* arg);

/**
 * Centralized error reporting with plugin context awareness
 * 
 * Provides consistent error message formatting across all plugins, including
 * plugin identification for easier debugging. Messages are written to stderr
 * with immediate flushing to ensure they appear promptly.
 * 
 * Safe to call from any context, including during initialization failures
 * when plugin context may not be fully established.
 * 
 * @param context Plugin context for identification (NULL-safe, reports as "unknown")
 * @param message Descriptive error message to log
 */
void log_error(plugin_context_t* context, const char* message);

/**
 * Plugin initialization with comprehensive resource setup and error handling
 * 
 * This is the primary entry point for plugin setup, called by individual plugins
 * during their initialization phase. Establishes all infrastructure needed for
 * plugin operation within the processing pipeline:
 * 
 * - Allocates and initializes plugin context structure  
 * - Creates thread-safe input queue with specified capacity
 * - Launches background processing thread
 * - Performs comprehensive error checking with cleanup on failure
 * - Supports multiple instances through dynamic allocation
 * 
 * Error Handling:
 * - Validates all parameters before any resource allocation
 * - Cleans up partial initialization state on failure
 * - Returns descriptive error messages for debugging
 * - Guarantees no memory leaks even when initialization fails
 * 
 * @param process_function Plugin's transformation function (e.g., plugin_transform)
 * @param name Plugin identifier string (must point to static/constant storage)
 * @param queue_size Maximum number of items the input queue can buffer
 * @param out_context Output parameter - receives the newly created context pointer
 * @return NULL on successful initialization, descriptive error message on failure
 */
const char* common_plugin_init(const char* (*process_function)(const char*), 
                               const char* name, 
                               int queue_size,
                               plugin_context_t** out_context);

/**
 * Get plugin name from context
 * 
 * @param ctx Plugin context
 * @return Plugin name string, or "uninitialized" if context is NULL
 */
const char* plugin_context_get_name(plugin_context_t* ctx);

/**
 * Submit work item to plugin's queue
 * 
 * @param ctx Plugin context
 * @param str Input string to process
 * @return NULL on success, error message on failure
 */
const char* plugin_context_place_work(plugin_context_t* ctx, const char* str);

/**
 * Attach plugin to next stage in pipeline
 * 
 * @param ctx Plugin context
 * @param next_place_work Function to call when forwarding items
 * @param next_wait_finished Function to call when waiting for downstream completion
 */
void plugin_context_attach(plugin_context_t* ctx,
                           const char* (*next_place_work)(const char*),
                           const char* (*next_wait_finished)(void));

/**
 * Wait for plugin to complete all processing
 * 
 * @param ctx Plugin context
 * @return NULL on success, error message on failure
 */
const char* plugin_context_wait_finished(plugin_context_t* ctx);

/**
 * Finalize plugin and free all resources
 * 
 * @param ctx Plugin context (will be freed)
 * @return NULL on success, error message on failure
 */
const char* plugin_context_fini(plugin_context_t* ctx);

#endif // PLUGIN_COMMON_H