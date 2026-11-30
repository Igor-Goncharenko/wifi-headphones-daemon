#ifndef DEVICES_MANAGER_H
#define DEVICES_MANAGER_H

#include <stdatomic.h>
#include <stdbool.h>
#include <threads.h>

typedef struct DeviceManager {
    bool initialized;

    atomic_bool running;
    thrd_t thrd;
} DeviceManager;

bool device_manager_init(void);
void device_manager_destroy(void);

#endif /* DEVICES_MANAGER_H */
