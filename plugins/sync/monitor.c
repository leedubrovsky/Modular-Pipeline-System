#include "monitor.h"

/**
* Initialize a monitor
* @param monitor Pointer to monitor structure
* @return 0 on success, -1 on failure
*/
int monitor_init(monitor_t* monitor)
{
    if (!monitor)
    {
        return -1;
    }
    else if (pthread_mutex_init(&monitor->mutex, NULL) != 0)
    {
        return -1;
    }
    else if (pthread_cond_init(&monitor->condition, NULL)){
        return -1;
    }
    else{
        monitor->signaled = 0;
        return 0;
    }

}

/**
* Destroy a monitor and free its resources
* @param monitor Pointer to monitor structure
*/
void monitor_destroy(monitor_t* monitor)
{
    if (!monitor)
    {
        return;
    }
    pthread_cond_destroy(&monitor->condition);
    pthread_mutex_destroy(&monitor->mutex);

}

/**
* Signal a monitor (sets the monitor state)
* @param monitor Pointer to monitor structure
*/
void monitor_signal(monitor_t* monitor)
{
    if (!monitor)
    {
        return;
    }
    pthread_mutex_lock(&monitor->mutex);
    monitor->signaled = 1;
    pthread_cond_broadcast(&monitor->condition);//////////////////changed to broadcast
    pthread_mutex_unlock(&monitor->mutex);

}
/**
* Reset a monitor (clears the monitor state)
* @param monitor Pointer to monitor structure
*/
void monitor_reset(monitor_t* monitor)
{
    if (!monitor)
    {
        return;
    }
    pthread_mutex_lock(&monitor->mutex);
    monitor->signaled = 0;
    pthread_mutex_unlock(&monitor->mutex);

}
/**
* Wait for a monitor to be signaled (infinite wait)
* @param monitor Pointer to monitor structure
* @return 0 on success, -1 on error
*/
int monitor_wait(monitor_t* monitor)
{
    if (!monitor)
    {
        return -1;
    }
    else
    {
        pthread_mutex_lock(&monitor->mutex);
        while (monitor->signaled == 0){
            if (pthread_cond_wait(&monitor->condition, &monitor->mutex) != 0){
                pthread_mutex_unlock(&monitor->mutex);

                return -1;
            }
        }
        pthread_mutex_unlock(&monitor->mutex);

        return 0;
    }

}
