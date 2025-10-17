/**
 * plugin_common.c - Core infrastructure shared across all plugin implementations
 * 
 * This module provides the fundamental runtime services needed by every plugin:
 * - Thread-safe queue management for inter-plugin communication
 * - Background processing threads to handle pipeline data flow
 * - Memory lifecycle management for transformed strings
 * - Coordinated shutdown protocol to ensure clean termination
 * 
 * Memory Management Philosophy:
 * - Plugin transform functions allocate new strings (via malloc/strdup)
 * - Framework takes ownership and ensures proper cleanup
 * - No memory leaks even during error conditions or shutdown
 * 
 * Threading Model:
 * - Each plugin runs a background consumer thread
 * - Consumer threads process queue items asynchronously
 * - Main thread handles plugin lifecycle and coordination
 * - Thread-safe operations protect shared state and output
 * 
 * MULTIPLE INSTANCE SUPPORT:
 * - Each plugin instance gets its own context via out_context parameter
 * - Plugins store returned context in their own static variable
 * - Multiple instances of same plugin type fully supported
 */

#include "plugin_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>

/**
 * Thread-safe stdout synchronization functions
 * These use POSIX flockfile/funlockfile to prevent output interleaving between threads
 * Critical for readable debug output when multiple plugins run concurrently
 */
void lock_stdout(void) { 
    flockfile(stdout);  // Acquire exclusive access to stdout stream
}

void unlock_stdout(void) { 
    funlockfile(stdout);  // Release exclusive access to stdout stream
}

/**
 * Centralized error logging with plugin context awareness
 * Provides consistent error message formatting across all plugins
 * Safe to call with NULL context (reports as "unknown" plugin)
 */
void log_error(plugin_context_t* context, const char* message) {
    // Extract plugin name safely, defaulting to "unknown" if context is invalid
    const char* plugin_name = (context && context->name) ? context->name : "unknown";
    
    // Write formatted error message to stderr with immediate flush
    fprintf(stderr, "[ERROR][%s] - %s\n", plugin_name, message);
    fflush(stderr);  // Ensure error appears immediately for debugging
}

/**
 * Background processing thread - the heart of each plugin's operation
 * 
 * This function runs in its own thread for each plugin, continuously processing
 * items from the plugin's input queue. It handles:
 * - Normal string processing through the plugin's transform function
 * - Special <END> signal forwarding for clean pipeline shutdown
 * - Memory management for both input and output strings
 * - Coordination with downstream plugins in the processing chain
 * 
 * Memory Management Rules:
 * - Input items are freed immediately after processing
 * - Transform results are freed after forwarding to next plugin
 * - <END> signal is freed after forwarding (if applicable)
 * - No memory leaks even during error conditions
 */
void *plugin_consumer_thread(void *arg)
{
    plugin_context_t *ctx = (plugin_context_t *)arg;
    
    // Validate thread argument - should never be NULL but defensive programming
    if (NULL == ctx) {
        log_error(NULL, "Consumer thread received null context");
        return NULL;
    }

    // Main event loop - process items until shutdown
    while (1)
    {
        // Block until next item arrives or queue shuts down
        // This is where the thread spends most of its time waiting
        char *input_item = consumer_producer_get(&ctx->queue);
        
        // NULL return indicates queue shutdown and complete drain
        // No more items will ever be available, time to exit
        if (NULL == input_item) {
            break;
        }

        // Check for pipeline termination signal
        // <END> is a special control message that triggers shutdown
        if (strcmp(input_item, "<END>") == 0)
        {
            // Forward shutdown signal to next plugin in chain (if any)
            // This ensures orderly shutdown propagates through entire pipeline
            if (NULL != ctx->next_place_work) {
                ctx->next_place_work(input_item);
                
                // Wait for downstream plugin to complete shutdown
                // This prevents race conditions during pipeline teardown
                if (NULL != ctx->next_wait_finished) {
                    ctx->next_wait_finished();
                }
            }
            
            free(input_item); // Clean up the <END> signal string
            break; // Exit the processing loop
        }

        // Apply this plugin's transformation to the input string
        // The transform function allocates a new string for the result
        const char *transformed = NULL;
        if (NULL != ctx->process_function) {
            transformed = ctx->process_function(input_item);
        }
        
        // Free input immediately after transformation to minimize memory usage
        free(input_item);

        // Forward transformed result to next plugin (if any)
        if (NULL != transformed) {
            if (NULL != ctx->next_place_work) {
                // Pass result to next stage of pipeline
                // next_place_work will make its own copy, so we must free ours
                ctx->next_place_work(transformed);
            }
            
            // Always free the transformation result to prevent leaks
            // This is critical - transform functions allocate new strings
            free((void *)transformed);
        }
    }

    // Notify queue that processing is complete
    // This signals any threads waiting on plugin_wait_finished()
    consumer_producer_signal_finished(&ctx->queue);
    return NULL;
}

/**
 * Initialize a plugin with comprehensive error handling and resource management
 * 
 * UPDATED: Now returns context via output parameter to support multiple instances
 * 
 * This is the main entry point called by individual plugins during their initialization.
 * It sets up all the infrastructure needed for the plugin to operate:
 * - Allocates and initializes the plugin context
 * - Creates the input queue for receiving work items
 * - Starts the background processing thread
 * - Handles all error conditions with proper cleanup
 * 
 * Error Handling Philosophy:
 * - Validate all inputs before any allocation
 * - Clean up partial initialization on failure
 * - Return descriptive error messages for debugging
 * - Leave no memory leaks even when initialization fails
 * 
 * @param process_function Plugin's transformation function (e.g., plugin_transform)
 * @param name Plugin identifier string (must be static/constant)
 * @param queue_size Maximum number of items the input queue can hold
 * @param out_context Output parameter - receives the newly created context
 * @return NULL on success, descriptive error message on failure
 */
const char *common_plugin_init(const char *(*process_function)(const char *),
                               const char *name,
                               int queue_size,
                               plugin_context_t** out_context)
{
    // Validate input parameters
    if (NULL == process_function) {
        return "Process function cannot be NULL";
    }
    if (NULL == name || strlen(name) == 0) {
        return "Plugin name is required";
    }
    if (queue_size <= 0) {
        return "Queue size must be positive";
    }
    if (NULL == out_context) {
        return "Output context pointer cannot be NULL";
    }

    // Allocate plugin context structure for THIS instance
    plugin_context_t* plugin_state = malloc(sizeof(plugin_context_t));
    if (NULL == plugin_state) {
        return "Memory allocation failed for plugin context";
    }

    // Zero-initialize the context
    memset(plugin_state, 0, sizeof(plugin_context_t));
    
    // Set up plugin configuration
    plugin_state->name = name;
    plugin_state->process_function = process_function;
    plugin_state->next_place_work = NULL;
    plugin_state->next_wait_finished = NULL;

    // Initialize the embedded consumer-producer queue
    const char *queue_error = consumer_producer_init(&plugin_state->queue, queue_size);
    if (NULL != queue_error) {
        free(plugin_state);
        return queue_error;
    }

    // Create background processing thread
    int thread_result = pthread_create(&plugin_state->consumer_thread, NULL,
                                     plugin_consumer_thread, plugin_state);
    if (thread_result != 0) {
        fprintf(stderr, "[ERROR][common_plugin_init] - pthread_create: %s\n", strerror(thread_result));
        consumer_producer_destroy(&plugin_state->queue);
        free(plugin_state);
        return "Thread creation failed";
    }

    // Return the context to the caller
    *out_context = plugin_state;
    return NULL; // Successful initialization
}

/**
 * Context-based API implementations
 * These functions operate on specific plugin contexts to support multiple instances
 */

const char *plugin_context_get_name(plugin_context_t* ctx)
{
    return (NULL != ctx) ? ctx->name : "uninitialized";
}

const char *plugin_context_place_work(plugin_context_t* ctx, const char *str)
{
    if (NULL == ctx)
        return "Plugin not initialized";
    if (NULL == str)
        return "Invalid null string provided";
    
    // Delegate to the consumer-producer queue implementation
    return consumer_producer_put(&ctx->queue, str);
}

void plugin_context_attach(plugin_context_t* ctx,
                           const char* (*next_place_work)(const char*),
                           const char* (*next_wait_finished)(void))
{
    if (NULL != ctx) {
        ctx->next_place_work = next_place_work;
        ctx->next_wait_finished = next_wait_finished;
    }
}

const char *plugin_context_wait_finished(plugin_context_t* ctx)
{
    if (NULL == ctx)
        return "Plugin not initialized";
    
    // Wait for queue to be fully drained after shutdown signal
    int wait_result = consumer_producer_wait_finished(&ctx->queue);
    return (wait_result == 0) ? NULL : "Failed to wait for completion";
}

const char *plugin_context_fini(plugin_context_t* ctx)
{
    if (NULL == ctx)
        return NULL; // Nothing to clean up

    // Wait for background processing thread to complete
    // This ensures all queued items are processed before cleanup
    int rc = pthread_join(ctx->consumer_thread, NULL);
    if (rc != 0) {
        fprintf(stderr, "[ERROR][plugin_context_fini] - pthread_join: %s\n", strerror(rc));
        /* continue cleanup despite join failure */
    }
    
    // Destroy the consumer-producer queue and its resources
    consumer_producer_destroy(&ctx->queue);
    
    // Free the plugin context memory
    free(ctx);
    
    return NULL; // Success
}