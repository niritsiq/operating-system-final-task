#ifndef PLUGIN_SDK_H
#define PLUGIN_SDK_H

/**
 * Plugin SDK - Standard interface definitions for dynamic plugin loading
 * 
 * This header defines the contract between the main application and plugin modules.
 * It provides both function pointer typedefs for dynamic loading (dlsym) and 
 * function prototypes that plugins must implement.
 * 
 * The main application uses these typedefs when loading plugins dynamically:
 * - Loads plugin .so files using dlopen()
 * - Resolves function symbols using dlsym() with these typedefs
 * - Manages plugin lifecycle through the standard interface
 */

// Function pointer typedefs for dynamic symbol resolution in main application
typedef const char* (*plugin_init_func_t)(int queue_size);                    // Plugin initialization
typedef const char* (*plugin_fini_func_t)(void);                             // Plugin cleanup/shutdown  
typedef const char* (*plugin_place_work_func_t)(const char* str);            // Submit work to plugin
typedef const char* (*plugin_wait_finished_func_t)(void);                    // Wait for plugin completion
typedef void (*plugin_attach_func_t)(const char* (*next_place_work)(const char*));  // Basic plugin chaining
typedef void (*plugin_attach_full_func_t)(const char* (*next_place_work)(const char*), const char* (*next_wait_finished)(void));  // Advanced plugin chaining with shutdown coordination

/**
 * Retrieve the plugin's identifying name/label
 * 
 * Returns a constant string that identifies this plugin instance. Used by the
 * framework for logging, debugging, and error reporting. The returned string
 * points to static storage and should not be modified or freed by the caller.
 * 
 * @return Plugin identifier string (constant, no need to free)
 */
const char* plugin_get_name(void);

/**
 * Initialize plugin infrastructure and start background processing
 * 
 * Sets up all resources needed for plugin operation including:
 * - Internal work queue with specified capacity
 * - Background processing thread for asynchronous operation
 * - Synchronization primitives for thread safety
 * 
 * Must be called before any other plugin operations. Failure leaves plugin
 * in uninitialized state requiring no cleanup.
 * 
 * @param queue_size Maximum number of work items that can be buffered
 * @return NULL on successful initialization, descriptive error message on failure
 */
const char* plugin_init(int queue_size);

/**
 * Shutdown plugin and release all allocated resources
 * 
 * Performs orderly plugin termination:
 * - Signals background thread to stop processing
 * - Waits for thread completion to ensure clean shutdown
 * - Releases all memory and system resources
 * - Safe to call multiple times (idempotent)
 * 
 * After successful finalization, plugin must be re-initialized before reuse.
 * 
 * @return NULL on successful cleanup, error message if shutdown failed
 */
const char* plugin_fini(void);

/**
 * Submit a work item to the plugin's processing queue
 * 
 * Adds a string to the plugin's input queue for asynchronous processing by
 * the background thread. The plugin creates an internal copy of the string,
 * so the caller retains ownership of the original.
 * 
 * Operation is non-blocking if queue has space, otherwise blocks until space
 * becomes available. Will fail immediately if plugin is shut down.
 * 
 * @param str Input string to process (must be null-terminated, will be copied)
 * @return NULL on successful submission, error message if queue full or plugin shutdown
 */
const char* plugin_place_work(const char* str);

/**
 * Connect this plugin to the next stage in the processing pipeline
 * 
 * Establishes the data flow connection by providing the function that this
 * plugin should call to forward processed results. Forms the basic plugin
 * chain for pipeline processing.
 * 
 * Must be called after plugin initialization but before processing begins.
 * Can be called with NULL to disconnect from downstream processing.
 * 
 * @param next_place_work Function to call when forwarding processed items (NULL to disconnect)
 */
void plugin_attach(const char* (*next_place_work)(const char*));

/**
 * Connect this plugin to the next stage with full shutdown coordination
 * 
 * Extended version of plugin_attach that also provides the downstream plugin's
 * wait_finished function. This enables proper coordination during pipeline
 * shutdown, ensuring orderly termination cascades through the entire chain.
 * 
 * Recommended for robust pipeline implementations where clean shutdown is critical.
 * 
 * @param next_place_work Function to call when forwarding processed items
 * @param next_wait_finished Function to call when waiting for downstream completion
 */
void plugin_attach_full(const char* (*next_place_work)(const char*),
                        const char* (*next_wait_finished)(void));

/**
 * Block until plugin completes all processing and reaches shutdown state
 * 
 * Synchronization function that blocks the calling thread until:
 * - Plugin's input queue has been drained of all work items
 * - Background processing thread has finished and signaled completion
 * - Plugin is ready for safe finalization
 * 
 * Essential for coordinated pipeline shutdown where plugins must complete
 * processing in dependency order. Should be called after plugin_place_work
 * submissions have ended but before plugin_fini.
 * 
 * @return NULL when plugin has finished processing, error message on timeout or failure
 */
const char* plugin_wait_finished(void);

#endif // PLUGIN_SDK_H