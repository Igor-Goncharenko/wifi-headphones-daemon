#include "app.h"
#include "logger.h"

#include <stdio.h>
#include <stdlib.h>

static bool init_logger(void) {
    if (!logger_init()) {
        fprintf(stderr, "logger_init failed\n");
        return false;
    }
    if (!logger_add_file(stdout, LOG_LEVEL_DEBUG, LOG_LEVEL_WARN)) {
        fprintf(stderr, "logger_add_file failed\n");
        logger_destroy();
        return false;
    }
    if (!logger_add_file(stderr, LOG_LEVEL_ERROR, LOG_LEVEL_ERROR)) {
        fprintf(stderr, "logger_add_file failed\n");
        logger_destroy();
        return false;
    }
    return true;
}

int main(void) {
    if (!init_logger()) {
        fprintf(stderr, "Logger initialization failed\n");
        return EXIT_FAILURE;
    }
    if (!app_init()) {
        log_error("Failed to init app\n");
        return EXIT_FAILURE;
    }

    app_stop();
    logger_destroy();
    return EXIT_SUCCESS;
}
