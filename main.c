#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <unistd.h>

typedef const char* (*plugin_init_func_t)(int queue_size);
typedef const char* (*plugin_fini_func_t)(void);
typedef const char* (*plugin_place_work_func_t)(const char* str);
typedef void (*plugin_attach_func_t)(const char* (*next_place_work)(const char*));
typedef const char* (*plugin_wait_finished_func_t)(void);

typedef struct {
    plugin_init_func_t init;
    plugin_fini_func_t fini;
    plugin_place_work_func_t place_work;
    plugin_attach_func_t attach;
    plugin_wait_finished_func_t wait_finished;
    char* name;
    void* handle;
} plugin_handle_t;

void print_usage(void);
int parse_arguments(int argc, char* argv[], int* queue_size, int* num_plugins);
int load_plugin(plugin_handle_t* plugin, const char* plugin_name);
int initialize_plugins(plugin_handle_t* plugins, int num_plugins, int queue_size);
void attach_plugins(plugin_handle_t* plugins, int num_plugins);
int process_input(plugin_handle_t* plugins, int num_plugins);  // ← This fixes your error
int wait_for_plugins(plugin_handle_t* plugins, int num_plugins);
void cleanup_plugins(plugin_handle_t* plugins, int num_plugins);

void print_usage(void)
{
    printf("Usage: ./analyzer <queue_size> <plugin1> <plugin2> ... <pluginN>\n\n");
    printf("Arguments:\n");
    printf("  queue_size    Maximum number of items in each plugin's queue\n");
    printf("  plugin1..N    Names of plugins to load (without .so extension)\n\n");
    printf("Available plugins:\n");
    printf("  logger        - Logs all strings that pass through\n");
    printf("  typewriter    - Simulates typewriter effect with delays\n");
    printf("  uppercaser    - Converts strings to uppercase\n");
    printf("  rotator       - Move every character to the right. Last character moves to the beginning.\n");
    printf("  flipper       - Reverses the order of characters\n");
    printf("  expander      - Expands each character with spaces\n\n");

}

int parse_positive_number(const char* string, int* output)
{
    int value = 0;
    if (string == NULL || *string == '\0')
    {
        return 0;
    }
    const char* p = string;

    while (*p != '\0')
    {
        if (*p >'9' || *p<'0')
        {
            return 0;
        }
        value = value * 10 + (*p - '0');
        ++p;
    }
    if (value <= 0)
    {
        return 0;
    }
    *output = value;
    return 1;
}


int parse_arguments(int argc, char* argv[], int* queue_size, int* num_plugins) {
    if (argc < 3)
    {
        fprintf(stderr, "Error in the arguments that were inserted");
        print_usage();
        return 1;
    }
    if (!parse_positive_number(argv[1], queue_size))
    {
        fprintf(stderr, "Error queue size needs to be positive");
        print_usage();
        return 1;
    }
    *num_plugins = argc-2;
    return 0;
}

/**
 * Load a single plugin - Step 2 from assignment PDF
 */
int load_plugin(plugin_handle_t* plugin, const char* plugin_name) {
    // TODO: Construct filename by appending .so
    // TODO: Load using dlopen with RTLD_NOW | RTLD_LOCAL
    // TODO: Use dlsym to resolve all required plugin interface functions
    // TODO: Store plugin name and validate all functions loaded
    // Return 0 on success, -1 on failure
    char file_name_ending[] = ".so";
    char filename[256];
    if (!plugin_name)
    {
        return -1;
    }
    strcpy(filename,plugin_name);
    strcat(filename, file_name_ending);
    if (!plugin)
    {
        return -1;
    }
    plugin->handle = dlopen(filename, RTLD_NOW | RTLD_LOCAL);
    if (!plugin->handle)
    {
        (void)dlerror();
        fprintf(stderr, "Error in downloading the plugin: %s\n", plugin_name);
        return -1;
    }
    (void)dlerror();
    plugin->init = (const char* (*)(int)) dlsym(plugin->handle, "plugin_init");
    const char* error = dlerror();
    if (error != NULL) {
        fprintf(stderr, "Error loading symbol: plugin_init in the plugin: %s\n", error);
        return -1;
    }

    plugin->fini = (const char* (*)(void)) dlsym(plugin->handle, "plugin_fini");
    error = dlerror();
    if (error != NULL) {
        fprintf(stderr, "Error loading symbol: plugin_fini in the plugin: %s\n", error);
        return -1;
    }

    plugin->place_work = (const char* (*)(const char*)) dlsym(plugin->handle, "plugin_place_work");
    error = dlerror();
    if (error != NULL) {
        fprintf(stderr, "Error loading symbol: plugin_place_work in the plugin: %s\n", error);
        return -1;
    }

    plugin->attach = (void (*)(const char* (*)(const char*))) dlsym(plugin->handle, "plugin_attach");
    error = dlerror();
    if (error != NULL) {
        fprintf(stderr, "Error loading symbol: plugin_attach in the plugin: %s\n", error);
        return -1;
    }

    plugin->wait_finished = (const char* (*)(void)) dlsym(plugin->handle, "plugin_wait_finished");
    error = dlerror();
    if (error != NULL) {
        fprintf(stderr, "Error loading symbol: plugin_wait_finished in the  plugin: %s\n", error);
        return -1;
    }
    plugin->name = malloc(strlen(plugin_name) + 1);
    if (!plugin->name)
    {
        fprintf(stderr, "Error doing memory allocation for the plugin_name");
        dlclose(plugin->handle);
        return -1;
    }
    strcpy(plugin->name, plugin_name);


    if (!plugin->init || !plugin->fini ||!plugin->place_work ||!plugin->attach ||!plugin->wait_finished)
    {
        fprintf(stderr, "Error loading symbol: from plugin: %s\n",plugin_name);
        free(plugin->name);
        dlclose(plugin->handle);
        return -1;
    }

    return 0; 
}

/**
 * Initialize all plugins - Step 3 from assignment PDF
 */
int initialize_plugins(plugin_handle_t* plugins, int num_plugins, int queue_size) {
    // TODO: Call each plugin's init(queue_size) function
    // TODO: Return -1 if any plugin fails to initialize
    for (int i = 0; i < num_plugins; i++)
    {
        const char* res = plugins[i].init(queue_size);
        if (res != NULL)
        {
            fprintf(stderr, "Failed to initialize plugin '%s': %s\n", plugins[i].name, res);
            return -1;

        }

    }
    return 0; 
}

/**
 * Attach plugins together in chain - Step 4 from assignment PDF
 */
void attach_plugins(plugin_handle_t* plugins, int num_plugins) {
    // TODO: For plugin i, call attach to plugin[i+1].place_work
    // TODO: Don't attach the last plugin to anything
    for (int i=0; i < num_plugins -1; i++)
    {
        plugins[i].attach(plugins[i+1].place_work);
    }
}

/**
 * Process input from STDIN - Step 5 from assignment PDF
 */
int process_input(plugin_handle_t* plugins, int num_plugins) {
    // TODO: Use fgets() to read lines up to 1024 characters
    // TODO: Remove trailing newline if present
    // TODO: Send to first plugin using place_work()
    // TODO: Break on <END> signal
    char line_num_array[1025];
    while ( fgets(line_num_array,sizeof(line_num_array),stdin) != NULL)
    {
        if((strlen(line_num_array) > 0) && (line_num_array[strlen(line_num_array)-1] == '\n'))
        {
            line_num_array[strlen(line_num_array)-1] = '\0';
        }
        if (num_plugins > 0)
        {
            const char* error_res = plugins[0].place_work(line_num_array);

            if (error_res != NULL)
            {
                fprintf(stderr, "Failed sending to first plugin: %s\n", error_res);
                return -1;
            }
            
        }
        if ((line_num_array[0] == '<') && (line_num_array[1] == 'E') && (line_num_array[2] == 'N') && (line_num_array[3] == 'D') && (line_num_array[4] == '>') && (line_num_array[5] == '\0'))
            {
                break;
            }
        
    }
    fclose(stdin);
    return 0;
    
}

/**
 * Wait for all plugins to finish - Step 6 from assignment PDF
 */
int wait_for_plugins(plugin_handle_t* plugins, int num_plugins) {
    //tODO: Call each plugin's wait_finished() in order
    for (int i =0; i<num_plugins; i++)
    {
        const char* res = plugins[i].wait_finished();
        if (res != NULL)
        {
            fprintf(stderr, "Failed wating to plugin: %s\n", res);
            return -1;

        }
    }
    return 0; 
}

/**
 * Cleanup all plugins - Step 7 from assignment PDF
 */
void cleanup_plugins(plugin_handle_t* plugins, int num_plugins) {
    // TODO: Call each plugin's fini()
    // TODO: Free allocated memory
    // TODO: Use dlclose() to unload plugins
    for (int i = 0; i < num_plugins; i++)
    {
        if (plugins[i].fini)
        {
            const char* res = plugins[i].fini();
            if (res != NULL)
            {
                fprintf(stderr, "Failed cleaning plugin: %s\n", res);
            }
        }
        if (plugins[i].name)
        {
            free(plugins[i].name);
        }
        if (plugins[i].handle)
        {
            dlclose(plugins[i].handle);
        }
    }
}


int main(int argc, char* argv[]) {
    int queue_size = 0, num_plugins = 0;

    if (parse_arguments(argc, argv, &queue_size, &num_plugins) != 0) {
        return 1;
    }

    plugin_handle_t* plugins = calloc(num_plugins, sizeof(plugin_handle_t));
    if (!plugins) {
        fprintf(stderr, "Error: could not allocate plugins list.\n");
        return 1;
    }

    int ok = 1;

    //goiing to load the plugins
    for (int i = 0; i < num_plugins; i++) {
        if (load_plugin(&plugins[i], argv[i + 2]) != 0) {
            fprintf(stderr, "Failed to load plugin: %s\n", argv[i + 2]);
            print_usage();
            ok = 0;
            break;
        }
    }
    if (!ok) {
        free(plugins);
        return 1;
    }

    //initialize it
    if (initialize_plugins(plugins, num_plugins, queue_size) != 0) {
        cleanup_plugins(plugins, num_plugins);
        free(plugins);
        return 2;
    }

    // Attach
    attach_plugins(plugins, num_plugins);

    // Input
    int prc = process_input(plugins, num_plugins);
    if (prc != 0) {
        cleanup_plugins(plugins, num_plugins);
        free(plugins);
        return 3;
    }

    // Wait & cleanup
    cleanup_plugins(plugins, num_plugins);
    free(plugins);

    printf("Pipeline shutdown complete\n");
    return 0;
}