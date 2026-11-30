#include "control_api/server.h"

#include "control_api/router.h"
#include "logger.h"

#include <mongoose.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <threads.h>

static ControlApiServer server = {.initialized = false};

static void ev_handler(struct mg_connection *conn, int ev, void *ev_data) {
    if (ev == MG_EV_HTTP_MSG) {
        struct mg_http_message *hm = (struct mg_http_message *)ev_data;
        HttpMethod method = router_parse_method(hm->method);
        RouteMatch match = router_match(hm->uri, method);

        if (match.status == 200) {
            if (match.handler != NULL) {
                match.handler(conn, hm, match.args);
            } else {
                mg_http_reply(conn, 501, "", "Not Implemented\n");
            }
        } else if (match.status == 405) {
            mg_http_reply(conn, 405, "", "Method Not Allowed\n");
        } else {
            mg_http_reply(conn, 404, "", "Not Found\n");
        }
    }
}

static int control_api_thread(void *arg) {
    (void)arg;

    while (atomic_load(&server.running)) {
        mg_mgr_poll(&server.mgr, 1000);
    }

    return 0;
}

bool control_api_init(void) {
    if (server.initialized) {
        log_error("control api server already initialized");
        return false;
    }

    // Init event manager
    mg_mgr_init(&server.mgr);
    mg_wakeup_init(&server.mgr);
    // Setup listener
    if (mg_http_listen(&server.mgr, "http://localhost:8000", ev_handler, NULL) == NULL) {
        log_error("mg_http_listen failed");
        mg_mgr_free(&server.mgr);
        return false;
    }

    atomic_store(&server.running, true);
    if (thrd_create(&server.thread, control_api_thread, NULL) != thrd_success) {
        log_error("failed to create thread");
        atomic_store(&server.running, false);
        mg_mgr_free(&server.mgr);
        return false;
    }

    server.initialized = true;
    return true;
}

void control_api_destroy(void) {
    if (!server.initialized) {
        log_warn("control api server not initialized");
        return;
    }

    if (!atomic_exchange(&server.running, false)) {
        return;
    }
    mg_wakeup(&server.mgr, server.wakeup_conn_id, NULL, 0);
    if (thrd_join(server.thread, NULL) != thrd_success) {
        log_error("failed to thrd_join");
    }

    mg_mgr_free(&server.mgr);
}
