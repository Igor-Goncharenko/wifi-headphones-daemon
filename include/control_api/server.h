#ifndef WHD_CONTROL_API_SERVER_H
#define WHD_CONTROL_API_SERVER_H

#include <mongoose.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <threads.h>

typedef struct ControlApiServer {
    bool initialized;

    thrd_t thread;
    volatile atomic_bool running;

    struct mg_mgr mgr;  // mongoose event manager
    unsigned long wakeup_conn_id;
} ControlApiServer;

bool control_api_init(void);
void control_api_destroy(void);

#endif /* WHD_CONTROL_API_SERVER_H */
