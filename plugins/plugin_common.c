#include "plugin_common.h"
#include <stdio.h>
#include <stdlib.h>


static plugin_context_t g_context;
/**
* Generic consumer thread function
* This function runs in a separate thread and processes items from the queue
* @param arg Pointer to plugin_context_t
* @return NULL
*/
void* plugin_consumer_thread(void* arg)
{
    plugin_context_t* context = (plugin_context_t*)arg;
    while(1)
    {
        char* item = consumer_producer_get(context->queue);
        if (item == NULL)
        {
            break;
        }
        if ((item[0] == '<') && (item[1] == 'E') && (item[2] == 'N') && (item[3] == 'D') && (item[4] == '>') && (item[5] == '\0'))
        {
            if (context->next_place_work)
            {
                context->next_place_work("<END>");
            }
            free(item);
            break;
        }
        const char* string_process_function = context->process_function(item);
        free(item);
        if (string_process_function)
        {
            if (context->next_place_work)
            {
                const char* string_to_the_next_plugin = context->next_place_work(string_process_function);
                if (string_to_the_next_plugin != NULL)
                {
                    log_error(context, string_to_the_next_plugin);///////////////////////////////////////////////////////////
                }
            }
            free((char*)string_process_function);
        }

    }
    context->finished = 1;
    return NULL;

}


/**
* Print error message in the format [ERROR][Plugin Name] - message
* @param context Plugin context
* @param message Error message
*/
void log_error(plugin_context_t* context, const char* message)//////////////////////////////////in the end delete log error and log info
{
    fprintf(stderr, "[ERROR][%s] - %s\n", context->name, message);
}


/**
* Print info message in the format [INFO][Plugin Name] - message
* @param context Plugin context
* @param message Info message
*/
void log_info(plugin_context_t* context, const char* message)//////////////////////////////////in the end delete log error and log info
{
    printf("[INFO][%s] - %s\n", context->name,message);
}


/**
* Get the plugin's name
* @return The plugin's name (should not be modified or freed)
*/
__attribute__((visibility("default")))
const char* plugin_get_name(void)
{
    if (g_context.name != NULL)
    {
        return g_context.name;
    }
    else
    {
        return "error message on failure-> couldnt get plugin name";
    }
}


/**
* Initialize the common plugin infrastructure with the specified queue size
* @param process_function Plugin-specific processing function
* @param name Plugin name
* @param queue_size Maximum number of items that can be queued
* @return NULL on success, error message on failure
*/
const char* common_plugin_init(const char* (*process_function)(const char*),
const char* name, int queue_size)
{
    if (!process_function || !name || (queue_size <= 0))
    {
        return "error message on failure-> !process_function || !name || !queue_size failed";
    }
    if (g_context.initialized)
    {
        return "error message on failure-> g_context has been already initialized";
    }
    g_context.name = name;
    g_context.queue = NULL;
    g_context.consumer_thread = 0;
    g_context.next_place_work = NULL;
    g_context.process_function = process_function;
    g_context.initialized = 0;
    g_context.finished = 0;

    g_context.queue = malloc(sizeof(consumer_producer_t));
    if (!g_context.queue)
    {
        return "error message on failure-> g_context.queue memory allocation faild";
    }
    const char* queue_init_status = consumer_producer_init(g_context.queue, queue_size);
    if (queue_init_status != NULL)
    {
        free(g_context.queue);
        g_context.queue = NULL;
        return queue_init_status;
    }
    if (pthread_create(&g_context.consumer_thread, NULL, plugin_consumer_thread, &g_context) != 0 )
    {
        consumer_producer_destroy(g_context.queue);
        free(g_context.queue);
        g_context.queue = NULL;
        return "error message on failure-> create thread using pthread_create faild";
    }
    g_context.initialized = 1;
    return NULL;

}


/**
* Initialize the plugin with the specified queue size - calls
common_plugin_init
* This function should be implemented by each plugin
* @param queue_size Maximum number of items that can be queued
* @return NULL on success, error message on failure
*/
//__attribute__((visibility("default")))
//const char* plugin_init(int queue_size);///////////////////////////////////////dont need it?
//{
    //return common_plugin_init(g_context.process_function ,g_context.name ,queue_size);///////////////////////////////////////
//}


/**
* Finalize the plugin - drain queue and terminate thread gracefully (i.e.
pthread_join)
* @return NULL on success, error message on failure
*/
__attribute__((visibility("default")))
const char* plugin_fini(void)
{
    if (!g_context.initialized)
    {
        return "error message on failure-> g_context.initialized failed";
    }
    consumer_producer_signal_finished(g_context.queue);
    if (pthread_join(g_context.consumer_thread, NULL) != 0)
    {
        return "error message on failure-> joining threads by pthread_join failed";
    }
    if (g_context.queue)
    {
        consumer_producer_destroy(g_context.queue);
        free(g_context.queue);
        g_context.queue = NULL;

    }
    g_context.name = NULL;
    g_context.queue = NULL;
    g_context.consumer_thread = 0;
    g_context.next_place_work = NULL;
    g_context.process_function = NULL;
    g_context.initialized = 0;
    g_context.finished = 0;

    return NULL;

}


/**
* Place work (a string) into the plugin's queue
* @param str The string to process (plugin takes ownership if it allocates
new memory)
* @return NULL on success, error message on failure
*/
__attribute__((visibility("default")))
const char* plugin_place_work(const char* str)
{
    if (!g_context.initialized || !g_context.queue || !str)
    {
        return "error message on failure-> (!g_context.initialized || !g_context.queue || !str) failed";
    }
    else
    {
        return consumer_producer_put(g_context.queue, str);
    }
}


/**
* Attach this plugin to the next plugin in the chain
* @param next_place_work Function pointer to the next plugin's place_work
function
*/
__attribute__((visibility("default")))
void plugin_attach(const char* (*next_place_work)(const char*))
{
    if (g_context.initialized)
    {
        g_context.next_place_work = next_place_work;
    }
    else
    {
        printf("error message on failure-> g_context.initialized failed");
    }
}


/**
* Wait until the plugin has finished processing all work and is ready to
shutdown
* This is a blocking function used for graceful shutdown coordination
* @return NULL on success, error message on failure
*/
__attribute__((visibility("default")))
const char* plugin_wait_finished(void)
{
    if (!g_context.queue || !g_context.initialized)
    {
        return "error message on failure-> (!g_context.queue || !g_context.initialized) failed";
    }
    if (consumer_producer_wait_finished(g_context.queue) != 0)
    {
        return "error message on failure-> waiting for the queue to be finished failed";
    }
   /* if (pthread_join(g_context.consumer_thread, NULL) != 0)
    {
        return "error message on failure-> joining threads by pthread_join failed";
    }*/
    return NULL;
}