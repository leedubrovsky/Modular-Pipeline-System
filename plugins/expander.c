#include "plugin_common.h"
#include <stdlib.h>
#include <string.h>

const char* plugin_transform(const char* input)
{
    int index = 0;
    if (!input)
    {
        return NULL;
    }
    if (strlen(input) == 0)
    {
        char* output = malloc(1);
        if (!output)
        {
            return NULL;
        }
        output[0] = '\0';
        return output;
    }
    size_t input_length = strlen(input);
    char* output = malloc(input_length * 2);
    if (!output)
    {
        return NULL;
    }
  
    for (int i = 0; i < input_length; i++)
    {
        output[index] = input[i];
        index++;
        if (i < input_length-1)
        {
            output[index] = ' ';
            index++;
        }
    }
    output[index] = '\0';
    return output;
}

const char* plugin_init(int queue_size) 
{
    return common_plugin_init(plugin_transform, "expander",queue_size);
}
