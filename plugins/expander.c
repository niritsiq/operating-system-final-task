// plugins/expander.c
// Function: Inserts a space character between each pair of adjacent characters in the input
// Behavior: Transforms "abc" to "a b c", "hello" to "h e l l o"
// Special cases: Empty strings remain empty, single characters are unchanged
// Memory: Allocates new string buffer approximately twice the original size

#include "plugin_common.h"
#include <string.h>
#include <stdlib.h>

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

const char *expander(const char *input)
{
    // Yoda-style null check for consistency
    if (NULL == input) {
        return NULL;
    }

    size_t input_length = strlen(input);
    
    // Handle edge cases using pointer-style allocation
    if (0 == input_length) {
        char *empty_str = malloc(1);
        if (NULL == empty_str) return NULL;
        *empty_str = '\0';
        return empty_str;
    }
    
    if (1 == input_length) {
        char *single_char_result = malloc(2);
        if (NULL == single_char_result) return NULL;
        single_char_result[0] = input[0];
        single_char_result[1] = '\0';
        return single_char_result;
    }

    // Calculate buffer size: character count + separator count + null terminator
    size_t buffer_size = input_length * 2;
    char *expanded_output = malloc(buffer_size);
    if (NULL == expanded_output) {
        return NULL;
    }

    // Use pointer arithmetic instead of indexing
    const char *read_ptr = input;
    char *write_ptr = expanded_output;
    
    // Copy first character without preceding space
    *write_ptr++ = *read_ptr++;
    
    // Process remaining characters with space separators
    while (*read_ptr != '\0') {
        *write_ptr++ = ' ';           // Insert space separator
        *write_ptr++ = *read_ptr++;   // Copy current character
    }
    
    // Null-terminate the expanded string
    *write_ptr = '\0';
    
    return expanded_output;
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size)
{
    return common_plugin_init(expander, "expander", queue_size, &my_context);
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