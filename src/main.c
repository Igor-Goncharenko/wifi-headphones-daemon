#include "app.h"
#include "logger.h"

#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static atomic_bool running = ATOMIC_VAR_INIT(false);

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

static void signal_handler(int signum) {
    (void)signum;
    log_debug("signal_handler: received SIGINT");
    atomic_store(&running, false);
}

static bool init_signals(void) {
    struct sigaction sa = {0};
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        log_error("sigaction: SIGINT");
        return false;
    }
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        log_error("sigaction: SIGTERM");
        return false;
    }
    return true;
}

int main(void) {
    if (!init_logger()) {
        fprintf(stderr, "Logger initialization failed\n");
        return EXIT_FAILURE;
    }
    if (!init_signals()) {
        log_error("Failed to init_signals\n");
        logger_destroy();
        return EXIT_FAILURE;
    }
    if (!app_init()) {
        log_error("Failed to init app\n");
        logger_destroy();
        return EXIT_FAILURE;
    }

    atomic_store(&running, true);

    while (running) {
        pause();
    }

    app_destroy();
    logger_destroy();
    return EXIT_SUCCESS;
}
