#include "devices/manager.h"

#include "logger.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <threads.h>

static DeviceManager manager = {.initialized = false};

static void sleep_ms(long ms) {
    struct timespec ts = {
        .tv_sec = ms / 1000,
        .tv_nsec = (ms % 1000) * 1000000L,
    };
    thrd_sleep(&ts, NULL);
}

static int device_manager_thrd(void *arg) {
    (void)arg;
    while (atomic_load(&manager.running)) {
        sleep_ms(100);
    }
    return 0;
}

bool device_manager_init(void) {
    if (manager.initialized) return false;

    atomic_init(&manager.running, true);
    if (thrd_create(&manager.thrd, device_manager_thrd, NULL) != thrd_success) {
        log_error("thrd_create failed");
        atomic_store(&manager.running, false);
        return false;
    }
    manager.initialized = true;
    return true;
}

void device_manager_destroy(void) {
    if (!manager.initialized) return;

    atomic_store(&manager.running, false);
    if (thrd_join(manager.thrd, NULL) != thrd_success) {
        log_error("thrd_join failed");
    }

    manager.initialized = false;
}
