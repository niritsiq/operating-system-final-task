/**
 * typewriter.c - Simulates old-school typewriter output effect
 * 
 * FUNCTIONALITY:
 * Displays text with typing animation - prefix appears immediately,
 * followed by character-by-character output with timing delays.
 * 
 * THREAD SAFETY: 
 * Acquires stdout mutex to ensure clean output without interference
 * from concurrent plugin executions.
 * 
 * MEMORY HANDLING:
 * Creates duplicate string for pipeline continuation downstream.
 */

#include "plugin_common.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h> /* for usleep timing functions */

// UPDATED: Each instance stores its own context
static plugin_context_t *my_context = NULL;

const char *typewriter(const char *input)
{
    if (NULL == input)
        return NULL;

    /* Acquire exclusive stdout access for clean typewriter simulation */
    lock_stdout();
    
    /* Display plugin label without delay */
    printf("[typewriter] ");
    fflush(stdout);
    
    /* Animate character-by-character output with 100ms intervals */
    for (int i = 0; input[i] != '\0'; ++i)
    {
        usleep(100000); /* pause between characters for typing effect */
        putchar(input[i]);
        fflush(stdout);
    }
    
    putchar('\n');
    fflush(stdout);
    unlock_stdout();

    /* Always return duplicated content for pipeline continuation */
    return strdup(input);
}

// Plugin SDK exports - using context-based API
__attribute__((visibility("default")))
const char *plugin_init(int queue_size)
{
    return common_plugin_init(typewriter, "typewriter", queue_size, &my_context);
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