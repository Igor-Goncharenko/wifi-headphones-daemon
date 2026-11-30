#ifndef DEVICES_DISCOVERY_H
#define DEVICES_DISCOVERY_H

#include <stdatomic.h>
#include <stdbool.h>
#include <threads.h>

typedef struct DiscoveryServer {
    bool initialized;

    atomic_bool discovery_running;
    thrd_t discovery_thrd;

    atomic_bool starter_running;
    thrd_t starter_thrd;
    bool starter_thrd_valid; /* guarded by api_mtx */

    atomic_int time_left;

    mtx_t api_mtx; /* serializes start/stop/destroy */
} DiscoveryServer;

/* Call once per process. */
bool discovery_init(void);

/* Call once, after all users stopped. Not idempotent. */
void discovery_destroy(void);

/* Starts discovery for `duration` seconds.
 * Returns false if already running or duration <= 0.
 * Thread-safe. */
bool discovery_start(int duration);

/* Stops discovery (if running) and waits for threads to finish.
 * Idempotent. Thread-safe. */
bool discovery_stop(void);

bool discovery_is_running(void);

#endif /* DEVICES_DISCOVERY_H */
