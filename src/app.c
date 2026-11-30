#include "app.h"

#include "control_api/server.h"
#include "devices/discovery.h"
#include "devices/manager.h"
#include "logger.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <threads.h>

static App app;

static const AppStateHandler FSM_HANDLERS[] = {
    {
        .state_required = APP_STATE_ANY,
        .event = APP_EVENT_STOP_REQUEST,
        .state_target = APP_STATE_STOPPED,
        .callback = NULL,
    },
    {
        .state_required = APP_STATE_UNINITIALIZED,
        .event = APP_EVENT_INIT_ERROR,
        .state_target = APP_STATE_INIT_FAILED,
        .callback = NULL,
    },
    {
        .state_required = APP_STATE_UNINITIALIZED,
        .event = APP_EVENT_INIT_FINISHED,
        .state_target = APP_STATE_INIT_SUCCESS,
        .callback = NULL,
    },
};
static const size_t FSM_HANDLERS_COUNT = sizeof(FSM_HANDLERS) / sizeof(FSM_HANDLERS[0]);

static void app_destroy(void) {
    discovery_destroy();
    mtx_destroy(&app.fsm_lock);
}

bool app_init(void) {
    if (mtx_init(&app.fsm_lock, mtx_plain) != thrd_success) {
        app.state = APP_STATE_INIT_FAILED;
        return false;
    }
    mtx_lock(&app.fsm_lock);
    app.state = APP_STATE_UNINITIALIZED;
    mtx_unlock(&app.fsm_lock);

    if (!control_api_start()) {
        log_error("control_api_start failed");
        goto error;
    }

    if (!discovery_init()) {
        log_error("discovery_init failed");
        goto error;
    }

    if (!device_manager_init()) {
        log_error("device_manager_init failed");
        device_manager_destroy();
        goto error;
    }

    // Call after all initializations
    if (!app_dispatch_event(APP_EVENT_INIT_FINISHED, NULL)) {
        log_error("app_dispatch_event failed");
        device_manager_destroy();
        goto error;
    }

    log_debug("finished successfully");
    return true;

error:
    log_error("app_init failed");
    mtx_lock(&app.fsm_lock);
    app.state = APP_STATE_INIT_FAILED;
    mtx_unlock(&app.fsm_lock);
    app_destroy();
    control_api_stop();
    return false;
}

void app_stop(void) {
    (void)app_dispatch_event(APP_EVENT_STOP_REQUEST, NULL);
    // Wait for all task to finish and then destroy
    control_api_stop();
    discovery_stop();
    // And then destroy
    app_destroy();
    log_debug("finished");
}

AppState app_get_state(void) {
    mtx_lock(&app.fsm_lock);
    AppState state = app.state;
    mtx_unlock(&app.fsm_lock);
    return state;
}

bool app_dispatch_event(AppEvent event, void *event_data) {
    mtx_lock(&app.fsm_lock);

    AppState current = app.state;
    bool transitioned = false;

    for (size_t i = 0; i < FSM_HANDLERS_COUNT; ++i) {
        bool state_matches = ((FSM_HANDLERS[i].state_required == APP_STATE_ANY) ||
                              (FSM_HANDLERS[i].state_required == current)) != 0;
        if (state_matches && FSM_HANDLERS[i].event == event) {
            if (FSM_HANDLERS[i].callback != NULL) {
                FSM_HANDLERS[i].callback(event_data);
            }
            app.state = FSM_HANDLERS[i].state_target;
            transitioned = true;
            log_info("State transitioned: 0x%02x -> 0x%02x (0x%02x)", current,
                     FSM_HANDLERS[i].state_target, FSM_HANDLERS[i].event);
            break;
        }
    }

    log_debug("finished");
    mtx_unlock(&app.fsm_lock);
    return transitioned;
}
