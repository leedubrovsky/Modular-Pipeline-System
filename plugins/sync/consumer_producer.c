#include "consumer_producer.h"
#include <stdlib.h>
#include <string.h>
/**
* Initialize a consumer-producer queue
* @param queue Pointer to queue structure
* @param capacity Maximum number of items
* @return NULL on success, error message on failure
*/
const char* consumer_producer_init(consumer_producer_t* queue, int capacity)
{
    if ( (!queue) || (capacity <= 0))
    {
        return "error message on failure-> the queue is invalid or the capacity is incorrect";
    }
    else{
        queue->items = malloc(capacity * sizeof(char*));
        if (!queue->items)
        {
            return "error message on failure-> memory allocation failed";
        }
        queue->capacity = capacity;
        queue->count = 0;
        queue->head = 0;
        queue->tail = 0;

        if (monitor_init(&queue->not_full_monitor) != 0 )
        {
            free(queue->items);
            return "error message on failure-> failed to initialize not_full_monitor";
        }
        if (monitor_init(&queue->not_empty_monitor) != 0 )
        {
            monitor_destroy(&queue->not_full_monitor);
            free(queue->items);
            return "error message on failure-> failed to initialize not_empty_monitor";
        }
        if (monitor_init(&queue->finished_monitor) != 0 )
        {
            monitor_destroy(&queue->not_full_monitor);
            monitor_destroy(&queue->not_empty_monitor);
            free(queue->items);
            return "error message on failure-> failed to initialize finished_monitor";
        }
        if (pthread_mutex_init(&queue->access_mutex, NULL) != 0 )
        {
            monitor_destroy(&queue->finished_monitor);
            monitor_destroy(&queue->not_empty_monitor);

            monitor_destroy(&queue->not_full_monitor);
            free(queue->items);
            return "error message on failure-> failed to initialize access_mutex";
        }

        monitor_signal(&queue->not_full_monitor);

        return NULL;
    }
}


/**
* Destroy a consumer-producer queue and free its resources
* @param queue Pointer to queue structure
*/
void consumer_producer_destroy(consumer_producer_t* queue)
{
    if (!queue)
    {
        return;
    }

    for (int i = 0; i < (queue->count); i++)
    {
        int queue_index_with_modulo = (queue->head +i) % (queue->capacity);
        free(queue->items[queue_index_with_modulo]);

    }
    free(queue->items);
    monitor_destroy(&queue->not_full_monitor);
    monitor_destroy(&queue->not_empty_monitor);
    monitor_destroy(&queue->finished_monitor);
    pthread_mutex_destroy(&queue->access_mutex);

}


/**
* Add an item to the queue (producer).
* Blocks if queue is full.
* @param queue Pointer to queue structure
* @param item String to add (queue takes ownership)
* @return NULL on success, error message on failure
*/
const char* consumer_producer_put(consumer_producer_t* queue, const char* item)
{
    if ((!queue) || !item){
        return "error message on failure-> invalid queue || item";
    }

    while(1){
        if (monitor_wait(&queue->not_full_monitor) !=0){
            return "error message on failure-> invalid queue failed at monitor_wait";
        }
    
    //monitor_wait(&queue->not_full_monitor);////////////////////////////////////////////////////////////////////
        pthread_mutex_lock(&queue->access_mutex);

        if ((queue->count) < (queue->capacity)){
            char* copy_queue  = malloc(strlen(item) +1);
            if (!copy_queue){
                pthread_mutex_unlock(&queue->access_mutex);
                return "error message on failure-> copy_queue memory allocation failed";
            }
            strcpy(copy_queue, item);

            queue->items[queue->tail] = copy_queue;
            /*if (!queue->items[queue->tail])///////////////////////////////////
            {
                return "error message on failure-> queue->items[queue->tail] memory allocation failed";
            }*/
    

            queue->tail = (queue->tail +1) % queue->capacity;
            queue->count = queue->count + 1;
            monitor_signal(&queue-> not_empty_monitor);

            if ((queue->count) < (queue->capacity)){
                monitor_signal(&queue->not_full_monitor);
            }
            else{
                monitor_reset(&queue->not_full_monitor);
            }

    //if (queue->count == queue->capacity)/////////////////////////////////////////////////////
    //{
    //    monitor_reset(&queue->not_full_monitor);
    //}
            pthread_mutex_unlock(&queue->access_mutex);
            return NULL;
        }
        else{
            monitor_reset(&queue->not_full_monitor);
            pthread_mutex_unlock(&queue->access_mutex);
        }
    
    }
}


/**
* Remove an item from the queue (consumer) and returns it.
* Blocks if queue is empty.
* @param queue Pointer to queue structure
* @return String item or NULL if queue is empty
*/
char* consumer_producer_get(consumer_producer_t* queue)
{
    if (!queue)
    {
        return NULL;
    }
    /*monitor_wait(&queue->not_empty_monitor);//////////////////////////////////////////////////////////////////
    char* get_item = queue->items[queue->head];
    queue->head = (queue->head + 1) % (queue->capacity);
    queue->count = queue->count - 1;
    monitor_signal(&queue->not_full_monitor);
    
    if (queue->count == 0)
    {
        monitor_reset(&queue->not_empty_monitor);
    }
    return get_item;*/
    while (1) {
        pthread_mutex_lock(&queue->access_mutex);
        

        if ((queue->count) > 0) 
        {
            char* item = queue->items[queue->head];
            queue->head = (queue->head + 1) % (queue->capacity);
            queue->count = queue->count - 1;

            monitor_signal(&queue->not_full_monitor);

            if ((queue->count) > 0)
            {
                monitor_signal(&queue->not_empty_monitor);
            } 
            else
             {
                monitor_reset(&queue->not_empty_monitor);
            }

            pthread_mutex_unlock(&queue->access_mutex);
            return item;
        }
        if ((queue->finished_monitor.signaled) && (queue->count == 0))
        {
            pthread_mutex_unlock(&queue->access_mutex);
            return NULL;
        }
        pthread_mutex_unlock(&queue->access_mutex);
        if (monitor_wait(&queue->not_empty_monitor) != 0)
        {
            return NULL;
        }
    }

}


/**
* Signal that processing is finished
* @param queue Pointer to queue structure
*/
void consumer_producer_signal_finished(consumer_producer_t* queue)
{
    if (!queue)
    {
        return;
    }
    monitor_signal(&queue->finished_monitor);
    monitor_signal(&queue->not_empty_monitor);


}


/**
* Wait for processing to be finished
* @param queue Pointer to queue structure
* @return 0 on success, -1 on timeout
*/
int consumer_producer_wait_finished(consumer_producer_t* queue)
{
    if (!queue)
    {
        return -1;
    }
    return monitor_wait(&queue->finished_monitor);
}