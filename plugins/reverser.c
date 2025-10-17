/*
 * Reverser Plugin - Word Order Inversion Component
 *
 * Purpose: Reverses the order of words in input strings while preserving individual words
 * Example: "hello world test" becomes "test world hello"
 * Algorithm: Manual parsing approach using character-by-character analysis
 * Memory: Dynamic buffer expansion strategy with word boundary detection
 */

#include "plugin_common.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdint.h>

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

/**
 * Custom word boundary detection - identifies whitespace separators
 */
static int is_word_separator(char ch)
{
    return (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\0');
}

/**
 * Manual word extraction without strtok - builds word list through parsing
 */
const char *reverser(const char *input)
{
    // Yoda-style input validation
    if (NULL == input) {
        return NULL;
    }
    
    size_t string_length = strlen(input);
    if (0 == string_length) {
        char *empty_result = malloc(1);
        if (NULL == empty_result) return NULL;
        *empty_result = '\0';
        return empty_result;
    }

    // Manual word parsing - character by character analysis
    const char *scan_ptr = input;
    char word_storage[128][64];  // Fixed-size word storage matrix
    int word_index = 0;
    
    // Parse words manually without strtok
    while (*scan_ptr != '\0' && word_index < 128) {
        // Skip leading separators
        while (is_word_separator(*scan_ptr) && *scan_ptr != '\0') {
            scan_ptr++;
        }
        
        // Extract current word character by character
        int char_pos = 0;
        while (!is_word_separator(*scan_ptr) && *scan_ptr != '\0' && char_pos < 63) {
            word_storage[word_index][char_pos++] = *scan_ptr++;
        }
        
        // Finalize current word if non-empty
        if (char_pos > 0) {
            word_storage[word_index][char_pos] = '\0';
            word_index++;
        }
    }
    
    // No words found case
    if (0 == word_index) {
        char *no_words = malloc(1);
        if (NULL == no_words) return NULL;
        *no_words = '\0';
        return no_words;
    }
    
    // Calculate total buffer requirements with overflow protection
    size_t total_chars = 0;
    for (int idx = 0; idx < word_index; idx++) {
        size_t word_len = strlen(word_storage[idx]);
        // Check for overflow before adding
        if (total_chars > SIZE_MAX - word_len) {
            return NULL; // Overflow would occur
        }
        total_chars += word_len;
    }
    
    // Add space separators (word_index - 1) with overflow check
    if (word_index > 1) {
        size_t separator_count = (size_t)(word_index - 1);
        if (total_chars > SIZE_MAX - separator_count) {
            return NULL; // Overflow would occur
        }
        total_chars += separator_count;
    }
    
    // Final overflow check for null terminator
    if (total_chars == SIZE_MAX) {
        return NULL;
    }
    
    // Allocate final output buffer
    char *reversed_output = malloc(total_chars + 1);
    if (NULL == reversed_output) {
        return NULL;
    }
    
    // Build reversed string using backward iteration
    char *output_ptr = reversed_output;
    for (int reverse_idx = word_index - 1; reverse_idx >= 0; reverse_idx--) {
        // Copy word characters using strcpy
        strcpy(output_ptr, word_storage[reverse_idx]);
        output_ptr += strlen(word_storage[reverse_idx]);
        
        // Add separator except for final word
        if (reverse_idx > 0) {
            *output_ptr++ = ' ';
        }
    }
    
    // Null termination
    *output_ptr = '\0';
    
    return reversed_output;
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size)
{
    return common_plugin_init(reverser, "reverser", queue_size, &my_context);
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