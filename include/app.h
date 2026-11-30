#ifndef WHD_APP_H
#define WHD_APP_H

#include <stdbool.h>
#include <stddef.h>
#include <threads.h>

/************************************************
 * App FSM *
 ************************************************/

typedef enum AppState {
    APP_STATE_UNINITIALIZED = 0x00,
    APP_STATE_INIT_SUCCESS = 0x01,
    APP_STATE_INIT_FAILED = 0x02,
    APP_STATE_STOPPED = 0x03,

    APP_STATE_ANY = 0xFF,
} AppState;

typedef enum AppEvent {
    APP_EVENT_INIT_FINISHED = 0x00,
    APP_EVENT_INIT_ERROR = 0x01,
    APP_EVENT_STOP_REQUEST = 0x02,
} AppEvent;

typedef void (*AppEventCallback)(void *);

typedef struct AppStateHandler {
    AppState state_required;
    AppEvent event;
    AppState state_target;
    AppEventCallback callback;
} AppStateHandler;

/************************************************
 * App Controller *
 ************************************************/

typedef struct App {
    bool initialized;

    AppState state;
    mtx_t fsm_lock;
} App;

/**
 * Initializes the main application structure and sets the state.
 * Must be called once at the start of the application.
 * In the event of an error, it cleans up everything that has been initialized.
 */
bool app_init(void);

/**
 * Stops all threads and performs cleanup.
 * Must be called once at the end of operation.
 */
void app_destroy(void);

AppState app_get_state(void);

bool app_dispatch_event(AppEvent event, void *event_data);

#endif /* WHD_APP_H */
