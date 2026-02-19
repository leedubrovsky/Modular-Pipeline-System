Modular Pipeline System Project

Overview
This project implements a modular, multithreaded string processing pipeline in C.
The system dynamically loads plugins as shared objects (.so files) and connects them into a processing chain. Each plugin runs in its own thread and communicates with other plugins using bounded producer-consumer queues.

The main application reads lines from STDIN and passes them through the pipeline. Each plugin performs a specific transformation on the string and forwards it to the next plugin. When the string <END> is received, the system shuts down gracefully.

Key Concepts

Multithreading using pthread

Synchronization with mutexes and condition variables

Monitor implementation to prevent missed signals

Bounded producer-consumer queue

Dynamic loading using dlopen and dlsym

Modular plugin-based architecture

Project Structure
main.c - Main application logic
build.sh - Build script
test.sh - Automated testing script
plugins/ - Contains all plugins and shared infrastructure
plugins/sync/ - Synchronization components (monitor and queue)

Compilation Environment
Developed and tested on Ubuntu 24.04 using gcc 13.
libraries were used: libdl and pthread.