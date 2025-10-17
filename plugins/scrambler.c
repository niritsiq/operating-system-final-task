// plugins/scrambler.c
// Function: Scrambles input strings by swapping adjacent character pairs
// Algorithm: Deterministic pair-wise character swapping (positions 0<->1, 2<->3, etc.)
// Examples: "hello" becomes "ehllo", "abcdef" becomes "badcfe"
// Memory: Creates new buffer for scrambled result, caller must free

#include "plugin_common.h"
#include <string.h>
#include <stdlib.h>

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

// Transform function: applies deterministic scrambling by swapping character pairs
const char *scrambler(const char *input)
{
    // Validate input parameter
    if (!input)
        return NULL;
    
    // Calculate input length for buffer allocation
    size_t len = strlen(input);
    
    // Handle edge cases: empty strings and single characters need no scrambling
    if (len <= 1) {
        return strdup(input); // Return copy for consistency
    }
    
    // Allocate buffer for scrambled result
    char *result = malloc(len + 1);
    if (!result)
        return NULL; // Memory allocation failed
    
    // Copy input to result buffer for in-place manipulation
    strcpy(result, input);
    
    // Apply scrambling algorithm: swap each pair of adjacent characters
    // Processes characters in groups of 2: (0,1), (2,3), (4,5), etc.
    // If string length is odd, the last character remains in place
    for (size_t i = 0; i < len - 1; i += 2)
    {
        char temp = result[i];         // Store first character of pair
        result[i] = result[i + 1];     // Move second character to first position
        result[i + 1] = temp;          // Move first character to second position
    }
    
    return result; // Caller takes ownership and must free
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size)
{
    // Register this plugin's transform function with the common framework
    // The framework handles threading, input/output queues, and plugin lifecycle
    return common_plugin_init(scrambler, "scrambler", queue_size, &my_context);
}

__attribute__((visibility("default")))
const char* plugin_get_name(void)
{
    return plugin_context_get_name(my_context);
}

__attribute__((visibility("default")))
const char* plugin_place_work(const char* str)
{
    return plugin_context_place_work(my_context, str);
}

__attribute__((visibility("default")))
void plugin_attach(const char* (*next_place_work)(const char*))
{
    plugin_context_attach(my_context, next_place_work, NULL);
}

__attribute__((visibility("default")))
void plugin_attach_full(const char* (*next_place_work)(const char*),
                        const char* (*next_wait_finished)(void))
{
    plugin_context_attach(my_context, next_place_work, next_wait_finished);
}

__attribute__((visibility("default")))
const char* plugin_wait_finished(void)
{
    return plugin_context_wait_finished(my_context);
}

__attribute__((visibility("default")))
const char* plugin_fini(void)
{
    const char* result = plugin_context_fini(my_context);
    my_context = NULL;
    return result;
}