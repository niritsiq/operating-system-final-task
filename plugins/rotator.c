// plugins/rotator.c
// Function: Performs right circular shift on string characters by one position
// Behavior: Transforms "hello" to "ohell", "abc" to "cab", empty/single chars unchanged
// Memory: Allocates new buffer and returns ownership to caller for cleanup

#include "plugin_common.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

// Internal helper: calculates string length with bounds checking
static size_t get_string_length(const char *text) {
    if (!text) return 0;
    size_t count = 0;
    while (text[count] != '\0') {
        count++;
    }
    return count;
}

// Internal helper: performs the actual character rotation logic
static void rotate_characters_right(char *destination, const char *source, size_t length) {
    if (length > 1) {
        // Place final character at the beginning
        destination[0] = source[length - 1];
        
        // Shift all other characters one position right
        for (size_t pos = 0; pos < length - 1; pos++) {
            destination[pos + 1] = source[pos];
        }
    } else if (length == 1) {
        destination[0] = source[0];
    }
    destination[length] = '\0';
}

// Main transformation: creates right-rotated version of input string
const char *rotator(const char *input) {
    // Validate input parameter
    if (!input) return NULL;
    
    // Calculate string dimensions
    size_t input_length = get_string_length(input);
    
    // Allocate buffer for rotated result
    char *result_buffer = malloc(input_length + 1);
    if (!result_buffer) return NULL; // Memory allocation failed
    
    // Apply rotation transformation
    rotate_characters_right(result_buffer, input, input_length);
    
    return result_buffer; // Caller assumes ownership
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size) {
    return common_plugin_init(rotator, "rotator", queue_size, &my_context);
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