// plugins/doubler.c
// Function: Creates a new string where each character from input appears twice consecutively
// Memory: Allocates result buffer that is twice the input length plus null terminator

#include "plugin_common.h"
#include <string.h>
#include <stdlib.h>

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

// Transform function: duplicates each character in the input string
const char *doubler(const char *input)
{
    // Validate input parameter
    if (NULL == input)
        return NULL;
    
    // Calculate input length and allocate output buffer (2x size + null terminator)
    size_t input_len = strlen(input);
    char *doubled_output = malloc(input_len * 2 + 1);
    if (NULL == doubled_output)
        return NULL; // Memory allocation failed

    // Process each character using pointer-style writing
    char *write_ptr = doubled_output;
    for (size_t idx = 0; idx < input_len; ++idx)
    {
        char current_char = input[idx];
        *write_ptr++ = current_char; // First copy of character
        *write_ptr++ = current_char; // Second copy of character
    }
    *write_ptr = '\0'; // Null-terminate the doubled string
    return doubled_output; // Caller takes ownership and must free
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size)
{
    return common_plugin_init(doubler, "doubler", queue_size, &my_context);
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