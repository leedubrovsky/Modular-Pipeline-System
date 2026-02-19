#include "plugin_common.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h> 

const char* plugin_transform(const char* input)
{
    if (!input)
    {
        return NULL;
    }
    printf("[typewriter] ");
    fflush(stdout);
    for (int i=0; i < strlen(input); i++)
    {
        printf("%c", input[i]);
        fflush(stdout);
        usleep(100000);
    }
    printf("\n");
    
    char* output = malloc(strlen(input) + 1);
    if (!output)
    {
        return NULL;
    }
    strcpy(output, input);
    return output;
}

const char* plugin_init(int queue_size) 
{
    return common_plugin_init(plugin_transform, "typewriter",queue_size);
}
