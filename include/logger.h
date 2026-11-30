#ifndef WHD_LOGGER_H
#define WHD_LOGGER_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <threads.h>

#ifndef __FILE_NAME__
#include <string.h>
#define __FILE_NAME__ (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)
#endif

#define LOGGER_LOG_BUF_SIZE 1024
#define LOGGER_MAX_FILES 16
#define LOGGER_QUEUE_SIZE 32

typedef enum LogLevel {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO = 1,
    LOG_LEVEL_WARN = 2,
    LOG_LEVEL_ERROR = 3,
} LogLevel;

typedef struct LoggerFile {
    FILE *fptr;
    LogLevel min_level;
    LogLevel max_level;
} LoggerFile;

typedef struct LoggerQueueItem {
    char text[LOGGER_LOG_BUF_SIZE];
    LogLevel level;
    atomic_bool ready;
} LoggerQueueItem;

typedef struct LoggerQueue {
    LoggerQueueItem items[LOGGER_QUEUE_SIZE];
    atomic_size_t reserve_index; /* single producer? no: MPSC, incremented atomically */
    size_t read_index;           /* single consumer only */

    thrd_t thrd;
    mtx_t mtx;
    cnd_t cnd;
    atomic_bool running;
    atomic_size_t active_producers;
    atomic_size_t dropped; /* messages lost due to queue overflow */
} LoggerQueue;

typedef struct Logger {
    bool initialized;

    LoggerFile files[LOGGER_MAX_FILES];
    size_t n_files;
    LoggerQueue q;
} Logger;

/* Call once per process. */
bool logger_init(void);

/* Call once per process, after all producer threads stopped.
 * May drop messages that are being published concurrently.
 * Repeated calls are no-ops. */
void logger_destroy(void);

/* Must be called before first logger_log. Not thread-safe. */
bool logger_add_file(FILE *fptr, LogLevel min_level, LogLevel max_level);
bool logger_add_file_by_path(const char *filepath, LogLevel min_level, LogLevel max_level);

/* Thread-safe. Non-blocking: drops the message if the queue is full. */
void logger_log(LogLevel level, const char *file, const char *func, int line, const char *fmt, ...);

/* Returns number of messages dropped due to overflow. */
size_t logger_get_dropped(void);

#define log_debug(...) logger_log(LOG_LEVEL_DEBUG, __FILE_NAME__, __func__, __LINE__, __VA_ARGS__)
#define log_info(...) logger_log(LOG_LEVEL_INFO, __FILE_NAME__, __func__, __LINE__, __VA_ARGS__)
#define log_warn(...) logger_log(LOG_LEVEL_WARN, __FILE_NAME__, __func__, __LINE__, __VA_ARGS__)
#define log_error(...) logger_log(LOG_LEVEL_ERROR, __FILE_NAME__, __func__, __LINE__, __VA_ARGS__)

#endif /* WHD_LOGGER_H */
