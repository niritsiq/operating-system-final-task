// plugins/flipper.c
// Function: Reverses the order of characters in the input string
// Behavior: "hello" becomes "olleh", "world" becomes "dlrow"
// Algorithm: Creates new string by copying characters in reverse order
// Memory: Allocates result buffer same size as input plus null terminator

#include "plugin_common.h"
#include <string.h>
#include <stdlib.h>

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

// Transform function: creates a new string with characters in reverse order
const char *flipper(const char *input)
{
    size_t len = strlen(input);
    // Allocate buffer same size as input plus space for null terminator
    char *result = malloc(len + 1);
    if (!result)
        return NULL; // Memory allocation failed

    // Copy characters from input to result in reverse order
    for (size_t i = 0; i < len; ++i)
    {
        result[i] = input[len - 1 - i]; // Last char becomes first, etc.
    }
    result[len] = '\0'; // Null-terminate the reversed string
    return result; // Caller takes ownership and must free
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size)
{
    return common_plugin_init(flipper, "flipper", queue_size, &my_context);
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