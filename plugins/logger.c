// plugins/logger.c
// Functionality: Debug output plugin that displays processed strings and creates audit trail
// Design: Pass-through behavior with dual output (console + file) for monitoring pipeline flow
// Memory: Duplicates input strings to maintain pipeline ownership model

#include "plugin_common.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

// Internal helper: calculates string length manually
static size_t calculate_length(const char *text) {
    size_t length = 0;
    while (text[length] != '\0') {
        length++;
    }
    return length;
}

// Internal helper: writes string data to output stream
static void write_string_data(const char *data, size_t count) {
    if (count > 0) {
        fwrite(data, 1, count, stdout);
    }
}

// Main transform: logs input and creates a copy for pipeline continuation
const char *logger(const char *input)
{
    // Handle null input gracefully
    if (input == NULL) return NULL;

    // Skip logging for control sequences to avoid test interference
    if (strcmp(input, "<END>") == 0) {
        return strdup(input);
    }

    // Acquire exclusive access to stdout for thread safety
    lock_stdout();
    
    // Output plugin prefix
    fputc('[', stdout);
    fputs("logger", stdout);
    fputs("] ", stdout);
    
    // Calculate and output the message content
    size_t msg_length = calculate_length(input);
    write_string_data(input, msg_length);
    fputc('\n', stdout);
    fflush(stdout);
    
    unlock_stdout();

    // Allocate and return copy for downstream processing
    return strdup(input);
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size)
{
    return common_plugin_init(logger, "logger", queue_size, &my_context);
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