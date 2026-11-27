#ifndef WHD_CONTROL_API_SERVER_H
#define WHD_CONTROL_API_SERVER_H

#include <mongoose.h>
#include <stdatomic.h>
#include <threads.h>

typedef struct ControlApiServer {
    thrd_t thread;
    volatile atomic_bool running;

    struct mg_mgr mgr;  // mongoose event manager
    unsigned long wakeup_conn_id;
} ControlApiServer;

bool control_api_start(void);
void control_api_stop(void);

#endif /* WHD_CONTROL_API_SERVER_H */
