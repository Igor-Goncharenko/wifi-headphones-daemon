#include "logger.h"

#include <stdarg.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <threads.h>

static Logger logger = {.initialized = false};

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

static size_t append(char *buf, size_t size, size_t off, const char *fmt, ...) {
    if (off >= size) {
        return size;
    }

    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf + off, size - off, fmt, ap);
    va_end(ap);

    if (n < 0) {
        return off;
    }

    size_t written = (size_t)n;

    if (written >= size - off) {
        return size;
    }

    return off + written;
}

static void log_format_file_func_line(char *buffer, size_t size, size_t *off, const char *file,
                                      const char *func, int line) {
    if (file == NULL && func == NULL && line == 0) {
        return;
    }

    const char *file_print = (file == NULL) ? "" : file;
    const char *colon1 =
        ((file != NULL && func != NULL) || (file != NULL && func == NULL && line > 0)) ? ":" : "";
    const char *func_print = (func == NULL) ? "" : func;
    const char *colon2 = (func != NULL && line > 0) ? ":" : "";

    if (line > 0) {
        *off = append(buffer, size, *off, "[%s%s%s%s%d] ", file_print, colon1, func_print, colon2,
                      line);
    } else {
        *off = append(buffer, size, *off, "[%s%s%s] ", file_print, colon1, func_print);
    }
}

static bool logger_queue_push(LogLevel level, const char *buf, size_t buf_len) {
    atomic_fetch_add_explicit(&logger.q.active_producers, 1, memory_order_acq_rel);

    bool ok = false;

    if (atomic_load(&logger.q.running)) {
        size_t slot_idx =
            atomic_fetch_add_explicit(&logger.q.reserve_index, 1, memory_order_relaxed);
        LoggerQueueItem *item = &logger.q.items[slot_idx % LOGGER_QUEUE_SIZE];

        if (!atomic_load_explicit(&item->ready, memory_order_acquire)) {
            item->level = level;
            memcpy(item->text, buf, buf_len);
            item->text[buf_len] = '\0';
            atomic_store_explicit(&item->ready, true, memory_order_release);

            mtx_lock(&logger.q.mtx);
            cnd_signal(&logger.q.cnd);
            mtx_unlock(&logger.q.mtx);

            ok = true;
        } else {
            atomic_fetch_add_explicit(&logger.q.dropped, 1, memory_order_relaxed);
        }
    } else {
        atomic_fetch_add_explicit(&logger.q.dropped, 1, memory_order_relaxed);
    }

    atomic_fetch_sub_explicit(&logger.q.active_producers, 1, memory_order_acq_rel);
    return ok;
}

static bool logger_queue_pop(LoggerQueueItem **out_slot) {
    LoggerQueueItem *slot = &logger.q.items[logger.q.read_index % LOGGER_QUEUE_SIZE];
    if (!atomic_load_explicit(&slot->ready, memory_order_acquire)) {
        return false;
    }

    *out_slot = slot;
    return true;
}

static void logger_queue_release(void) {
    LoggerQueueItem *item = &logger.q.items[logger.q.read_index % LOGGER_QUEUE_SIZE];
    atomic_store_explicit(&item->ready, false, memory_order_release);
    logger.q.read_index++;
}

static void logger_queue_log_item(const LoggerQueueItem *item) {
    for (size_t i = 0; i < logger.n_files; i++) {
        if (logger.files[i].fptr != NULL && logger.files[i].min_level <= item->level &&
            item->level <= logger.files[i].max_level) {
            fputs(item->text, logger.files[i].fptr);
        }
    }
}

static int logger_queue_thrd(void *arg) {
    (void)arg;

    LoggerQueueItem *item = NULL;

    mtx_lock(&logger.q.mtx);
    while (atomic_load(&logger.q.running)) {
        if (!logger_queue_pop(&item)) {
            cnd_wait(&logger.q.cnd, &logger.q.mtx);
            continue;
        }
        mtx_unlock(&logger.q.mtx);
        logger_queue_log_item(item);
        logger_queue_release();
        mtx_lock(&logger.q.mtx);
    }
    mtx_unlock(&logger.q.mtx);

    /* Drain remaining entries. Producers are stopped (active_producers == 0). */
    while (logger_queue_pop(&item)) {
        logger_queue_log_item(item);
        logger_queue_release();
    }

    return 0;
}

static bool logger_queue_init(void) {
    atomic_init(&logger.q.reserve_index, 0);
    atomic_init(&logger.q.active_producers, 0);
    atomic_init(&logger.q.dropped, 0);
    logger.q.read_index = 0;
    for (size_t i = 0; i < LOGGER_QUEUE_SIZE; ++i) {
        atomic_init(&logger.q.items[i].ready, false);
    }
    if (mtx_init(&logger.q.mtx, mtx_plain) != thrd_success) {
        return false;
    }
    if (cnd_init(&logger.q.cnd) != thrd_success) {
        mtx_destroy(&logger.q.mtx);
        return false;
    }
    atomic_init(&logger.q.running, true);
    if (thrd_create(&logger.q.thrd, logger_queue_thrd, NULL) != thrd_success) {
        atomic_store(&logger.q.running, false);
        cnd_destroy(&logger.q.cnd);
        mtx_destroy(&logger.q.mtx);
        return false;
    }
    return true;
}

static void logger_queue_destroy(void) {
    if (atomic_exchange(&logger.q.running, false)) {
        // wake up thread and display the remaining log entries
        mtx_lock(&logger.q.mtx);
        cnd_signal(&logger.q.cnd);
        mtx_unlock(&logger.q.mtx);
        while (atomic_load_explicit(&logger.q.active_producers, memory_order_acquire) != 0) {
            thrd_yield();
        }
        thrd_join(logger.q.thrd, NULL);

        cnd_destroy(&logger.q.cnd);
        mtx_destroy(&logger.q.mtx);
    }
}

bool logger_init(void) {
    if (logger.initialized) {
        return false;
    }
    if (!logger_queue_init()) {
        return false;
    }
    logger.initialized = true;
    return true;
}

void logger_destroy(void) {
    if (!logger.initialized) {
        return;
    }
    logger_queue_destroy();
    for (size_t i = 0; i < logger.n_files; i++) {
        fclose(logger.files[i].fptr);
    }
    logger.n_files = 0;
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

void logger_log(LogLevel level, const char *file, const char *func, int line, const char *fmt,
                ...) {
    char buffer[LOGGER_LOG_BUF_SIZE];
    size_t off = 0;

    off = append(buffer, sizeof(buffer), off, "[%s] ", level_to_str(level));
    log_format_file_func_line(buffer, sizeof(buffer), &off, file, func, line);

    va_list args;
    va_start(args, fmt);
    if (off < sizeof(buffer)) {
        int n = vsnprintf(buffer + off, sizeof(buffer) - off, fmt, args);
        if (n < 0) {
            off = append(buffer, sizeof(buffer), off, "<format error>");
        } else if (n > 0) {
            off += (size_t)n;
            if (off >= sizeof(buffer)) {
                off = sizeof(buffer) - 1;
            }
        }
    }
    va_end(args);

    off = append(buffer, sizeof(buffer), off, "\n");
    size_t buffer_len = off < sizeof(buffer) ? off : sizeof(buffer) - 1;
    /* No NUL here: logger_queue_push sets item->text[buf_len] = '\0'. */
    logger_queue_push(level, buffer, buffer_len);
}

size_t logger_get_dropped(void) {
    return atomic_load_explicit(&logger.q.dropped, memory_order_relaxed);
}
