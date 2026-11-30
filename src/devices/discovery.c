#include "devices/discovery.h"

#include "logger.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <threads.h>

static DiscoveryServer server = {.initialized = false};

/* Sleep for `ms` milliseconds. Short enough to react to flag changes. */
static void sleep_ms(long ms) {
    struct timespec ts = {
        .tv_sec = ms / 1000,
        .tv_nsec = (ms % 1000) * 1000000L,
    };
    thrd_sleep(&ts, NULL);
}

static int discovery_thread(void *arg) {
    (void)arg;
    while (atomic_load(&server.discovery_running)) {
        /* Real discovery logic goes here. Must check the flag periodically. */
        sleep_ms(200);
        log_debug("Discovery running...");
    }
    return 0;
}

static int discovery_starter(void *arg) {
    (void)arg;

    atomic_store(&server.discovery_running, true);
    if (thrd_create(&server.discovery_thrd, discovery_thread, NULL) != thrd_success) {
        log_error("discovery: thrd_create(discovery) failed");
        atomic_store(&server.discovery_running, false);
        atomic_store(&server.time_left, 0);
        atomic_store(&server.starter_running, false); /* unblock future start */
        return 1;
    }

    const int t = 100;
    while (atomic_load(&server.time_left) > 0) {
        sleep_ms(t);
        atomic_fetch_sub(&server.time_left, t);
    }

    atomic_store(&server.discovery_running, false);

    if (thrd_join(server.discovery_thrd, NULL) != thrd_success) {
        log_error("discovery: thrd_join(discovery) failed");
    }

    atomic_store(&server.starter_running, false); /* allow restart */
    return 0;
}

bool discovery_init(void) {
    if (server.initialized) {
        log_error("discovery server already initialized");
        return false;
    }
    if (mtx_init(&server.api_mtx, mtx_plain) != thrd_success) {
        log_error("discovery: mtx_init failed");
        return false;
    }
    atomic_init(&server.discovery_running, false);
    atomic_init(&server.starter_running, false);
    atomic_init(&server.time_left, 0);
    server.starter_thrd_valid = false;

    server.initialized = true;
    return true;
}

void discovery_destroy(void) {
    if (!server.initialized) {
        log_warn("discovery server not initialized");
        return;
    }
    (void)discovery_stop();
    mtx_destroy(&server.api_mtx);
    server.initialized = false;
}

bool discovery_start(int duration) {
    if (duration <= 0) {
        return false;
    }

    mtx_lock(&server.api_mtx);

    /* Reap the previous starter if it finished on its own. */
    if (server.starter_thrd_valid) {
        if (thrd_join(server.starter_thrd, NULL) != thrd_success) {
            log_error("discovery: thrd_join(previous starter) failed");
        }
        server.starter_thrd_valid = false;
    }

    /* Atomically claim the starter slot; if already taken, we're running. */
    if (atomic_exchange(&server.starter_running, true)) {
        mtx_unlock(&server.api_mtx);
        return false;
    }

    atomic_store(&server.time_left, duration * 1000); /* to ms */

    if (thrd_create(&server.starter_thrd, discovery_starter, NULL) != thrd_success) {
        log_error("discovery: thrd_create(starter) failed");
        atomic_store(&server.starter_running, false);
        atomic_store(&server.time_left, 0);
        mtx_unlock(&server.api_mtx);
        return false;
    }
    server.starter_thrd_valid = true;

    mtx_unlock(&server.api_mtx);
    return true;
}

bool discovery_stop(void) {
    mtx_lock(&server.api_mtx);

    atomic_store(&server.time_left, 0); /* wake starter */

    if (server.starter_thrd_valid) {
        if (thrd_join(server.starter_thrd, NULL) != thrd_success) {
            log_error("discovery: thrd_join(starter) failed");
        }
        server.starter_thrd_valid = false;
    }

    mtx_unlock(&server.api_mtx);
    return true;
}

bool discovery_is_running(void) {
    return atomic_load(&server.starter_running);
}
