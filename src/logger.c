#include "logger.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

static Logger logger;
static char buffer[LOGGER_LOG_BUF_SIZE];

static const char *level_to_str(LogLevel level) {
    switch (level) {
        case LOG_LEVEL_DEBUG:
            return "DEBUG";
        case LOG_LEVEL_INFO:
            return "INFO";
        case LOG_LEVEL_WARN:
            return "WARN";
        case LOG_LEVEL_ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
    }
}

bool logger_init(void) {
    return true;
}

void logger_destroy(void) {
    for (size_t i = 0; i < logger.n_files; i++) {
        fclose(logger.files[i].fptr);
    }
}

bool logger_add_file(FILE *fptr, LogLevel min_level, LogLevel max_level) {
    if (fptr == NULL) {
        return false;
    }
    if (logger.n_files >= LOGGER_MAX_FILES) {
        return false;
    }
    logger.files[logger.n_files++] = (LoggerFile){
        .fptr = fptr,
        .min_level = min_level,
        .max_level = max_level,
    };
    return true;
}

bool logger_add_file_by_path(const char *filepath, LogLevel min_level, LogLevel max_level) {
    FILE *fptr = fopen(filepath, "w");
    if (fptr == NULL) {
        return false;
    }
    if (!logger_add_file(fptr, min_level, max_level)) {
        fclose(fptr);
        return false;
    }
    return true;
}

void logger_log(LogLevel level, const char *fmt, ...) {
    volatile int len = 0;

    len += snprintf(buffer + len, LOGGER_LOG_BUF_SIZE - len, "[%s] ", level_to_str(level));

    va_list args;
    va_start(args, fmt);
    len += vsnprintf(buffer + len, LOGGER_LOG_BUF_SIZE - len, fmt, args);
    va_end(args);

    len += snprintf(buffer + len, LOGGER_LOG_BUF_SIZE - len, "\n");

    for (size_t i = 0; i < logger.n_files; i++) {
        if (logger.files[i].min_level <= level && level <= logger.files[i].max_level) {
            fputs(buffer, logger.files[i].fptr);
        }
    }
}
