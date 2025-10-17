/*
 * Modular Pipeline System - Main Application Controller
 * 
 * This application implements a dynamic plugin-based text processing pipeline
 * as specified in the Final Project PDF. The system loads plugins at runtime,
 * chains them together in sequence, and processes text input through the pipeline.
 * 
 * Key Features:
 * - Dynamic plugin loading via dlopen/dlmopen
 * - Support for multiple instances of the same plugin
 * - Thread-safe producer-consumer queue architecture
 * - Graceful shutdown and resource cleanup
 * - Comprehensive error handling and validation
 * - Case-sensitive plugin name matching (portable across filesystems)
 */

#define _GNU_SOURCE  // Enable GNU extensions for dlmopen support
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>      // Dynamic loading functions (dlopen, dlsym, dlclose)
#include <errno.h>      // Error number definitions
#include <limits.h>     // System limits (INT_MAX)
#include <unistd.h>     // POSIX functions (access)
#include <link.h>       // Link map definitions for dlmopen
#include <dirent.h>     // Directory operations (opendir, readdir, closedir)
#include "plugins/plugin_sdk.h"  // Plugin interface definitions

// System configuration constants
#define PLUGIN_MAX 32  // Maximum number of plugins supported in a single pipeline

// Platform-specific shared library extension detection
// Must match the plugin compilation settings in build.sh
#if defined(__APPLE__)
#define PLUGIN_EXT ".dylib"  // macOS dynamic library extension
#else
#define PLUGIN_EXT ".so"     // Linux/Unix shared object extension
#endif

/*
 * Enhanced plugin attachment interface supporting both legacy and modern patterns
 * This function pointer type enables plugins to receive both work placement and
 * completion synchronization callbacks from their successor in the pipeline
 */
typedef void (*plugin_attach_full_func_t)(const char* (*next_place_work)(const char*), 
                                           const char* (*next_wait_finished)(void));

/*
 * Plugin Handle Structure - Complete Plugin Interface Container
 * 
 * This structure encapsulates all aspects of a dynamically loaded plugin
 * as specified in the PDF requirements. Each plugin in the pipeline has
 * one instance of this structure containing all necessary function pointers
 * and metadata for proper plugin lifecycle management.
 */
typedef struct {
    // Core plugin lifecycle functions (required by PDF specification)
    plugin_init_func_t init;                    // Initialize plugin with queue size
    plugin_fini_func_t fini;                    // Clean shutdown and resource release
    plugin_place_work_func_t place_work;        // Submit work item to plugin's input queue
    
    // Plugin chaining interfaces (support both legacy and enhanced attachment)
    plugin_attach_func_t attach;                // Legacy attachment (work placement only)
    plugin_attach_full_func_t attach_full;      // Enhanced attachment (work + synchronization)
    plugin_wait_finished_func_t wait_finished;  // Wait for plugin completion
    
    // Plugin metadata and resource management
    char *name;                                  // Plugin identifier (dynamically allocated)
    void *handle;                                // Dynamic library handle for cleanup
} plugin_handle_t;

/*
 * Display comprehensive usage information for the modular pipeline system
 * 
 * CRITICAL: This output format is validated by automated testing systems
 * (referenced in Piazza). Any modifications to the exact text, spacing,
 * or formatting may cause test failures. The content matches PDF specifications
 * for required plugins and usage patterns.
 */
static void print_usage(void) {
    printf("Usage: ./analyzer <queue_size> <plugin1> <plugin2> ... <pluginN>\n\n");
    printf("Arguments:\n");
    printf("queue_size    Maximum number of items in each plugin's queue\n");
    printf("plugin1..N    Names of plugins to load (without .so extension)\n\n");
    printf("Available plugins:\n");
    printf("logger        - Logs all strings that pass through\n");
    printf("typewriter    - Simulates typewriter effect with delays\n");
    printf("uppercaser    - Converts strings to uppercase\n");
    printf("rotator       - Move every character to the right.  Last character moves to the beginning.\n");
    printf("flipper       - Reverses the order of characters\n");
    printf("expander      - Expands each character with spaces\n\n");
    printf("Example:\n");
    printf("./analyzer 20 uppercaser rotator logger\n");
    printf("echo 'hello' | ./analyzer 20 uppercaser rotator logger\n");
    printf("echo '<END>' | ./analyzer 20 uppercaser rotator logger\n");
}

/*
 * Robust Queue Size Parameter Validation
 * 
 * Parses and validates the queue_size command-line argument according to PDF
 * requirements. The queue size determines the maximum number of work items
 * that can be buffered in each plugin's producer-consumer queue.
 * 
 * Validation Requirements:
 * - Must be a valid decimal integer
 * - Must be strictly positive (> 0)
 * - Must fit within system integer range
 * - No trailing characters or whitespace allowed
 * 
 * @param input Raw string from command line argument
 * @param result Pointer to store validated integer result
 * @return 0 on success, -1 on validation failure
 */
static int parse_strictly_positive_int(const char *input, int *result) {
    char *endptr;
    long val;
    
    if (NULL == input || NULL == result) return -1;
    
    // Skip leading whitespace characters
    while (*input == ' ' || *input == '\t') ++input;
    if (*input == '\0') return -1;  // Empty string after whitespace removal
    
    errno = 0;  // Clear errno before strtol call
    endptr = NULL;
    val = strtol(input, &endptr, 10);
    
    // Comprehensive validation: format, range, and positivity checks
    if (endptr == input ||           // No digits found
        *endptr != '\0' ||           // Trailing characters present
        errno == ERANGE ||           // Numeric overflow/underflow
        val <= 0 ||                  // Not strictly positive
        val > INT_MAX) {             // Exceeds integer capacity
        return -1;
    }
    
    *result = (int)val;
    return 0;
}

/*
 * Plugin Instance Counting for Dynamic Loading Strategy
 * 
 * Determines how many instances of a specific plugin have already been loaded
 * in the current pipeline. This count drives the dynamic loading strategy:
 * - First instance (count = 0): Use dlopen() for standard loading
 * - Subsequent instances (count > 0): Use dlmopen() for separate namespaces
 * 
 * This approach enables multiple instances of the same plugin in a single
 * pipeline while avoiding symbol conflicts (as specified in Piazza discussion).
 * 
 * @param target Plugin name to count occurrences for
 * @param plugin_list Array of plugin names from command line
 * @param limit Index limit (current position in plugin loading)
 * @return Number of previous instances of the target plugin
 */
static int count_plugin_occurrences(const char *target, const char **plugin_list, int limit) {
    int occurrences;
    int pos;
    
    occurrences = 0;
    for (pos = 0; pos < limit; ++pos) {
        if (strcmp(plugin_list[pos], target) == 0) {
            occurrences++;
        }
    }
    return occurrences;
}

/*
 * Plugin Shared Library Discovery and Path Resolution (FIXED FOR MACOS)
 * 
 * Searches for plugin shared libraries in multiple standard locations
 * following the search order specified in PDF and Piazza discussions.
 * This flexible approach supports various development and deployment scenarios.
 * 
 * CRITICAL FIX: Performs case-sensitive filename matching to ensure portability
 * across case-sensitive (Linux) and case-insensitive (macOS) filesystems.
 * This prevents "Logger" from matching "logger.so" on macOS systems where
 * the default filesystem is case-insensitive.
 * 
 * Implementation Strategy:
 * 1. Use access() to check if file exists (fast preliminary check)
 * 2. Use readdir() to verify exact case match of filename
 * 3. Only return path if both checks pass
 * 
 * Search Order:
 * 1. "./<plugin_name><ext>" - Current directory (development)
 * 2. "./output/<plugin_name><ext>" - Build output directory (standard)
 * 3. "output/<plugin_name><ext>" - Alternative path format
 * 
 * The search uses the platform-appropriate file extension (.so or .dylib)
 * and returns the first accessible plugin file found with exact case match.
 * 
 * @param name Plugin name without extension (case-sensitive)
 * @return Dynamically allocated path string on success, NULL if not found
 */
static char *find_plugin_path(const char *name) {
    char *buf;
    DIR *dir;
    struct dirent *entry;
    char expected_filename[256];
    int found;
    
    buf = malloc(512);
    if (NULL == buf) return NULL;
    
    /* Construct expected filename for case-sensitive comparison */
    snprintf(expected_filename, sizeof(expected_filename), "%s%s", name, PLUGIN_EXT);
    
    /* Search location 1: Current directory */
    snprintf(buf, 512, "./%s", expected_filename);
    if (access(buf, F_OK) == 0) {
        /* Verify exact case match by scanning directory entries */
        dir = opendir(".");
        if (NULL != dir) {
            found = 0;
            while ((entry = readdir(dir)) != NULL) {
                if (strcmp(entry->d_name, expected_filename) == 0) {
                    found = 1;
                    break;
                }
            }
            closedir(dir);
            if (found) return buf;
        }
    }
    
    /* Search location 2: Standard build output directory */
    snprintf(buf, 512, "./output/%s", expected_filename);
    if (access(buf, F_OK) == 0) {
        /* Verify exact case match by scanning directory entries */
        dir = opendir("./output");
        if (NULL != dir) {
            found = 0;
            while ((entry = readdir(dir)) != NULL) {
                if (strcmp(entry->d_name, expected_filename) == 0) {
                    found = 1;
                    break;
                }
            }
            closedir(dir);
            if (found) return buf;
        }
    }
    
    /* Search location 3: Alternative output directory format */
    snprintf(buf, 512, "output/%s", expected_filename);
    if (access(buf, F_OK) == 0) {
        /* Verify exact case match by scanning directory entries */
        dir = opendir("output");
        if (NULL != dir) {
            found = 0;
            while ((entry = readdir(dir)) != NULL) {
                if (strcmp(entry->d_name, expected_filename) == 0) {
                    found = 1;
                    break;
                }
            }
            closedir(dir);
            if (found) return buf;
        }
    }
    
    /* Plugin not found in any search location */
    free(buf);
    return NULL;
}

/*
 * Comprehensive Plugin Resource Cleanup (PDF Step 7 Implementation)
 * 
 * Performs orderly shutdown of all loaded plugins and releases system resources.
 * This two-phase cleanup process ensures proper plugin finalization before
 * releasing memory and dynamic library handles.
 * 
 * Cleanup Phases:
 * 1. Plugin Finalization: Call fini() for each successfully initialized plugin
 *    - Allows plugins to clean up internal state, threads, and resources
 *    - Continues cleanup even if individual plugins report finalization errors
 * 
 * 2. System Resource Release: Close dynamic library handles and free memory
 *    - Releases dlopen/dlmopen handles to unload shared libraries
 *    - Frees dynamically allocated plugin name strings
 * 
 * @param arr Array of plugin handles to clean up
 * @param n Total number of plugin handles in array
 * @param n_fini Number of plugins that were successfully initialized (need fini)
 */
static void release_plugin_resources(plugin_handle_t *arr, int n, int n_fini) {
    int i;
    const char *err;
    
    // Phase 1: Plugin finalization - call fini() for initialized plugins
    for (i = 0; i < n_fini; ++i) {
        if (NULL != arr[i].fini) {
            err = arr[i].fini();
            if (NULL != err) {
                fprintf(stderr, "[ERROR] Plugin finalization warning for %s: %s\n", 
                        arr[i].name, err);
            }
        }
    }
    
    // Phase 2: System resource cleanup - handles and memory
    for (i = 0; i < n; ++i) {
        if (NULL != arr[i].handle) dlclose(arr[i].handle);  // Unload shared library
        free(arr[i].name);                          // Free plugin name string
    }
}

/*
 * Main Application Entry Point - Modular Pipeline System Controller
 * 
 * Implements the complete pipeline lifecycle as specified in the PDF:
 * 1. Parse and validate command-line arguments
 * 2. Load plugin shared libraries dynamically
 * 3. Initialize all plugins with queue configuration
 * 4. Chain plugins together in pipeline sequence
 * 5. Process input through the pipeline
 * 6. Synchronize plugin completion
 * 7. Clean up resources and shutdown
 * 8. Report final status
 */
int main(int argc, char **argv) {
    /* C89-compliant variable declarations - ALL at function start */
    int queue_size;
    int num_plugins;
    const char **plugin_names;
    plugin_handle_t *plugins;
    char stdin_line[1026];
    int i;
    const char *err;
    char *so_path;
    int prior;
    void *handle;
    const char *completion_error;
    int drain_ch;
    int explicit_end_received;
    
    /*
     * STEP 1: Command-Line Argument Parsing and Validation (PDF Step 1)
     * 
     * Required format: ./analyzer <queue_size> <plugin1> <plugin2> ... <pluginN>
     * - Minimum 3 arguments: program name, queue size, at least one plugin
     * - Queue size must be strictly positive integer
     * - Plugin count must be within system limits (1 to PLUGIN_MAX)
     */
    if (argc < 3) {
        fprintf(stderr, "[ERROR] Invalid arguments, must have at least queue_size and one plugin\n");
        print_usage();
        return 1;
    }
    
    // Parse and validate queue size parameter
    queue_size = 0;
    if (parse_strictly_positive_int(argv[1], &queue_size) != 0) {
        fprintf(stderr, "[ERROR] Invalid queue size, must be a strictly positive integer\n");
        print_usage();
        return 1;
    }
    
    // Validate plugin count and extract plugin names from arguments
    num_plugins = argc - 2;
    if (num_plugins < 1 || num_plugins > PLUGIN_MAX) {
        fprintf(stderr, "[ERROR] Invalid number of plugins\n");
        print_usage();
        return 1;
    }
    plugin_names = (const char **)&argv[2];
    
    // Allocate plugin handle array with zero initialization
    plugins = calloc(num_plugins, sizeof(plugin_handle_t));
    if (NULL == plugins) {
        fprintf(stderr, "[ERROR] Memory allocation failed\n");
        return 1;
    }

    /*
     * STEP 2: Dynamic Plugin Loading and Symbol Resolution (PDF Step 2)
     * 
     * For each plugin in the pipeline:
     * 1. Locate the shared library file in standard search paths
     * 2. Load the library using appropriate dynamic loading strategy
     * 3. Resolve all required plugin interface functions
     * 4. Validate that all mandatory symbols are present
     * 
     * Loading Strategy (Piazza discussion):
     * - First instance of plugin: Use dlopen() for standard namespace
     * - Additional instances: Use dlmopen() for isolated namespaces
     */
    for (i = 0; i < num_plugins; ++i) {
        // Store plugin name for error reporting and identification
        plugins[i].name = strdup(plugin_names[i]);
        if (NULL == plugins[i].name) {
            fprintf(stderr, "[ERROR] Memory allocation failed\n");
            release_plugin_resources(plugins, i, 0);
            free(plugins);
            return 1;
        }
        
        // Locate plugin shared library in standard search paths
        so_path = find_plugin_path(plugin_names[i]);
        if (NULL == so_path) {
            fprintf(stderr, "dl(m)open failed: Plugin '%s' not found\n", plugin_names[i]);
            print_usage();
            release_plugin_resources(plugins, i + 1, 0);
            free(plugins);
            return 1;
        }
        
        // Apply dynamic loading strategy based on instance count
        prior = count_plugin_occurrences(plugin_names[i], plugin_names, i);
        handle = (prior == 0) ? 
            dlopen(so_path, RTLD_NOW | RTLD_LOCAL) :          // First instance
            dlmopen(LM_ID_NEWLM, so_path, RTLD_NOW | RTLD_LOCAL); // Additional instances
        
        free(so_path);
        if (NULL == handle) {
            fprintf(stderr, "dl(m)open failed: %s\n", dlerror());
            print_usage();
            release_plugin_resources(plugins, i + 1, 0);
            free(plugins);
            return 1;
        }
        plugins[i].handle = handle;
        
        /*
         * Symbol Resolution: Extract all plugin interface functions
         * 
         * Each plugin must export the standard interface defined in plugin_sdk.h
         * These function pointers enable the main application to interact with
         * plugins without compile-time dependencies on specific implementations.
         */
        plugins[i].init = (plugin_init_func_t)dlsym(handle, "plugin_init");
        plugins[i].fini = (plugin_fini_func_t)dlsym(handle, "plugin_fini");
        plugins[i].place_work = (plugin_place_work_func_t)dlsym(handle, "plugin_place_work");
        plugins[i].attach = (plugin_attach_func_t)dlsym(handle, "plugin_attach");
        plugins[i].attach_full = (plugin_attach_full_func_t)dlsym(handle, "plugin_attach_full");
        plugins[i].wait_finished = (plugin_wait_finished_func_t)dlsym(handle, "plugin_wait_finished");
        
        // Validate all required functions are present
        if (NULL == plugins[i].init) {
            fprintf(stderr, "dlsym missing required function 'plugin_init' in plugin %s\n", plugin_names[i]);
            print_usage();
            release_plugin_resources(plugins, i + 1, 0);
            free(plugins);
            return 1;
        }
        if (NULL == plugins[i].fini) {
            fprintf(stderr, "dlsym missing required function 'plugin_fini' in plugin %s\n", plugin_names[i]);
            print_usage();
            release_plugin_resources(plugins, i + 1, 0);
            free(plugins);
            return 1;
        }
        if (NULL == plugins[i].place_work) {
            fprintf(stderr, "dlsym missing required function 'plugin_place_work' in plugin %s\n", plugin_names[i]);
            print_usage();
            release_plugin_resources(plugins, i + 1, 0);
            free(plugins);
            return 1;
        }
        if (NULL == plugins[i].attach && NULL == plugins[i].attach_full) {
            fprintf(stderr, "dlsym missing required function 'plugin_attach' or 'plugin_attach_full' in plugin %s\n", plugin_names[i]);
            print_usage();
            release_plugin_resources(plugins, i + 1, 0);
            free(plugins);
            return 1;
        }
        if (NULL == plugins[i].wait_finished) {
            fprintf(stderr, "dlsym missing required function 'plugin_wait_finished' in plugin %s\n", plugin_names[i]);
            print_usage();
            release_plugin_resources(plugins, i + 1, 0);
            free(plugins);
            return 1;
        }
    }

    /*
     * STEP 3: Plugin Initialization (PDF Step 3)
     * 
     * Initialize each plugin with the specified queue size. This phase:
     * - Creates internal data structures and thread-safe queues
     * - Starts background consumer threads for asynchronous processing
     * - Establishes the plugin's processing capacity and buffering limits
     * 
     * If any plugin fails initialization, the entire pipeline is aborted
     * and previously initialized plugins are properly finalized.
     */
    for (i = 0; i < num_plugins; ++i) {
        err = plugins[i].init(queue_size);
        if (NULL != err) {
            fprintf(stderr, "[ERROR] Plugin initialization failed for %s: %s\n", 
                    plugins[i].name, err);
            release_plugin_resources(plugins, num_plugins, i);
            free(plugins);
            return 2;
        }
    }

    /*
     * STEP 4: Pipeline Chain Assembly (PDF Step 4)
     * 
     * Connect each plugin to its successor in the processing pipeline.
     * Each plugin (except the last) receives function pointers to:
     * - Next plugin's work placement function (for forwarding processed data)
     * - Next plugin's completion synchronization function (for shutdown coordination)
     * 
     * Attachment Strategy:
     * - Prefer enhanced interface (attach_full) with completion synchronization
     * - Fall back to legacy interface (attach) for backwards compatibility
     */
    for (i = 0; i < num_plugins - 1; ++i) {
        // Use enhanced attachment interface if available
        if (NULL != plugins[i].attach_full) {
            plugins[i].attach_full(plugins[i + 1].place_work, plugins[i + 1].wait_finished);
        } else if (NULL != plugins[i].attach) {
            // Fall back to legacy attachment interface
            plugins[i].attach(plugins[i + 1].place_work);
        }
    }

    /*
     * STEP 5: Input Processing and Pipeline Feeding (PDF Step 5)
     * 
     * Read text lines from standard input and inject them into the pipeline.
     * Processing continues until an explicit "<END>" marker is received or EOF.
     * 
     * Input Handling:
     * - Strip trailing newlines from input lines
     * - Enforce 1024-character line length limit
     * - Handle EOF as implicit "<END>" signal
     * - Submit each line to the first plugin in the pipeline
     * 
     * CRITICAL: fgets() is a blocking call - it naturally waits for input
     * without any polling or busy-waiting. This satisfies the PDF requirement
     * for "proper blocking mechanisms" without using sleep/usleep patterns.
     */
    explicit_end_received = 0;
    while (fgets(stdin_line, sizeof(stdin_line), stdin) != NULL)
    {
        /* Trim trailing CR/LF characters */
        stdin_line[strcspn(stdin_line, "\r\n")] = '\0';

        /* Check for line length violation (max 1024 characters) */
        if (strlen(stdin_line) > 1024)
        {
            fprintf(stderr, "Warning: Input line exceeds 1024 characters. Ignoring the rest of the line.\n");
            /* Drain the rest of this physical line from stdin */
            while ((drain_ch = fgetc(stdin)) != '\n' && drain_ch != EOF)
                ; /* empty loop body */
            continue;
        }

        /* Submit work item to first plugin in pipeline */
        plugins[0].place_work(stdin_line);

        /* Check for explicit termination marker */
        if (strcmp(stdin_line, "<END>") == 0)
        {
            explicit_end_received = 1;
            break; /* Exit input loop - explicit termination */
        }
    }

    /* 
     * If we exited the input loop without seeing an explicit <END>,
     * inject the termination marker to ensure graceful pipeline shutdown.
     * This handles both:
     * - Piped input: echo "hello" | ./analyzer 20 logger
     * - Interactive terminal: User presses Ctrl+D
     */
    if (!explicit_end_received)
    {
        plugins[0].place_work("<END>");
    }

    /*
     * STEP 6: Plugin Completion Synchronization (PDF Step 6)
     * 
     * Wait for each plugin to complete processing in pipeline order.
     * This ensures all work items have been processed before cleanup begins.
     * Each plugin's wait_finished() call blocks until its consumer thread
     * has processed all items and terminated.
     */
    for (i = 0; i < num_plugins; ++i) {
        completion_error = plugins[i].wait_finished();
        if (NULL != completion_error) {
            fprintf(stderr, "[ERROR] Plugin completion error for %s: %s\n", 
                    plugins[i].name, completion_error);
        }
    }

    /*
     * STEP 7: Resource Cleanup and Plugin Unloading (PDF Step 7)
     * 
     * Perform comprehensive cleanup of all system resources:
     * - Call finalization functions for all plugins
     * - Close dynamic library handles
     * - Free allocated memory structures
     * - Ensure no resource leaks remain
     */
    release_plugin_resources(plugins, num_plugins, num_plugins);
    free(plugins);

    /*
     * STEP 8: Pipeline Shutdown Completion (PDF Step 8)
     * 
     * Report successful completion of the pipeline processing session.
     * This message confirms that all plugins have been properly shut down
     * and all resources have been released.
     */
    printf("Pipeline shutdown complete\n");
    return 0;
}