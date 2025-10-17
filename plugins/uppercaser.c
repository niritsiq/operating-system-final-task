/*
 * Uppercaser Plugin - Text Case Conversion Module
 *
 * Converts all alphabetic characters in input strings to their uppercase equivalents.
 * Non-alphabetic characters (numbers, punctuation, whitespace) remain unchanged.
 * 
 * Memory Management: Always allocates new string buffers to ensure consistent
 * ownership semantics across the plugin pipeline system.
 */

#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include "plugin_common.h"
#include "plugin_sdk.h"

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

// Uppercaser transformation function - converts input text to uppercase format
const char* uppercaser(const char* input_string) {
    // Validate input parameter to prevent null pointer dereference
    if (NULL == input_string) {
        return NULL;
    }

    // Calculate string length for memory allocation
    size_t string_length = strlen(input_string);
    
    // Allocate memory buffer for the uppercase result
    // Always create new string to maintain consistent memory ownership
    char* uppercase_result = malloc(string_length + 1);
    if (!uppercase_result) {
        return NULL; // Memory allocation failure
    }

    // Process each character individually for case conversion
    for (size_t character_index = 0; character_index < string_length; ++character_index) {
        // Cast to unsigned char prevents undefined behavior with extended ASCII
        // toupper() only affects alphabetic characters, others pass through unchanged
        uppercase_result[character_index] = (char)toupper((unsigned char)input_string[character_index]);
    }
    
    // Ensure proper null termination of the result string
    uppercase_result[string_length] = '\0';

    // Return ownership of the new uppercase string to the caller
    return uppercase_result;
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char* plugin_init(int queue_size) {
    return common_plugin_init(uppercaser, "uppercaser", queue_size, &my_context);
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