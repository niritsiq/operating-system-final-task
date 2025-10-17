// plugins/filter.c
// Function: Removes all vowel characters (a, e, i, o, u) from the input string
// Behavior: "hello world" becomes "hll wrld", "programming" becomes "prgrmmng"
// Case handling: Removes both uppercase and lowercase vowels
// Memory: Allocates result buffer same size as input (worst case: no vowels removed)

#include "plugin_common.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

// Helper function: checks if a character is a vowel (case-insensitive)
int is_vowel(char c)
{
    char lower = tolower(c); // Convert to lowercase for comparison
    return (lower == 'a' || lower == 'e' || lower == 'i' || lower == 'o' || lower == 'u');
}

// Transform function: creates a new string with all vowels removed
const char *filter(const char *input)
{
    size_t len = strlen(input);
    // Allocate buffer same size as input (worst case: no filtering needed)
    char *result = malloc(len + 1);
    if (!result)
        return NULL; // Memory allocation failed

    // Copy non-vowel characters to result buffer
    size_t result_pos = 0;
    for (size_t i = 0; i < len; ++i)
    {
        if (!is_vowel(input[i])) // Keep consonants, numbers, punctuation, etc.
        {
            result[result_pos++] = input[i];
        }
        // Vowels are skipped (filtered out)
    }
    result[result_pos] = '\0'; // Null-terminate the filtered string
    return result; // Caller takes ownership and must free
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size)
{
    return common_plugin_init(filter, "filter", queue_size, &my_context);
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