// plugins/counter.c
// Function: Adds a line counter prefix to each input string in the format "N: <line>".
// Implementation: Uses a static counter that increments for each processed line.
// Memory: Returns dynamically allocated strings that must be freed by the caller.

#include "plugin_common.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

static long counter_value = 0;

// Transform function: prepends line count to input string
const char *counter(const char *input)
{
    if (!input)
        return NULL;

    // Handle end-of-stream marker by resetting counter
    if (strcmp(input, "<END>") == 0) {
        counter_value = 0; // Reset for next pipeline run
        return strdup(input);
    }

    counter_value++;

    // Allocate buffer with space for counter digits, separator, input, and null terminator
    size_t input_len = strlen(input);
    char *output = malloc(input_len + 25); // Extra space for counter and formatting
    if (!output)
        return NULL;

    sprintf(output, "%ld: %s", counter_value, input);
    return output; // Caller takes ownership and will free
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size)
{
    counter_value = 0; // Initialize counter at plugin startup
    return common_plugin_init(counter, "counter", queue_size, &my_context);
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