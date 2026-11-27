#ifndef WHD_LOGGER_H
#define WHD_LOGGER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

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

#define LOGGER_MAX_FILES 16
typedef struct Logger {
    LoggerFile files[LOGGER_MAX_FILES];
    size_t n_files;
} Logger;

#define LOGGER_LOG_BUF_SIZE 1024

bool logger_init(void);
void logger_destroy(void);
bool logger_add_file(FILE *fptr, LogLevel min_level, LogLevel max_level);
bool logger_add_file_by_path(const char *filepath, LogLevel min_level, LogLevel max_level);
void logger_log(LogLevel level, const char *fmt, ...);

#define log_debug(...) logger_log(LOG_LEVEL_DEBUG, __VA_ARGS__)
#define log_info(...) logger_log(LOG_LEVEL_INFO, __VA_ARGS__)
#define log_warn(...) logger_log(LOG_LEVEL_WARN, __VA_ARGS__)
#define log_error(...) logger_log(LOG_LEVEL_ERROR, __VA_ARGS__)

#endif /* WHD_LOGGER_H */
