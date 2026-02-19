#include "plugin_common.h"
#include <stdlib.h>
#include <string.h>

const char* plugin_transform(const char* input)
{
    if (!input)
    {
        return NULL;
    }
    if (strlen(input) <= 1)
    {
        char* output = malloc(strlen(input) + 1);
        if (!output)
        {
            return NULL;
        }
        strcpy(output, input);
        return output;

    }
    char* output = malloc(strlen(input) + 1);
    if (!output)
    {
        return NULL;
    }

    output[0] = input[strlen(input) -1];
    
    for (int i = 0; i < strlen(input) -1; i++)
    {
        output[i +1] = input[i];
    }
    output[strlen(input)] = '\0';
    return output;
}

const char* plugin_init(int queue_size) 
{
    return common_plugin_init(plugin_transform, "rotator",queue_size);
}
