#include "control_api/router.h"

#include "logger.h"

#include <string.h>

static const Route ROUTES[] = {
    /* /system */
    {
        .methods = HTTP_GET,
        .path = "/system/status",
        .handler = NULL,
    },
    /* /devices */
    {
        .methods = HTTP_GET,
        .path = "/devices",
        .handler = NULL,
    },
    {
        .methods = HTTP_POST,
        .path = "/devices/*/connect",
        .handler = NULL,
    },
    {
        .methods = HTTP_POST,
        .path = "/devices/*/disconnect",
        .handler = NULL,
    },
    {
        .methods = HTTP_GET,
        .path = "/devices/*/battery",
        .handler = NULL,
    },
};
static const size_t N_ROUTES = sizeof(ROUTES) / sizeof(ROUTES[0]);

static const RoutePrefix API_PREFIX[] = {
    {
        .path = "/api/v1",
        .size = 7,
    },
};
static const size_t N_API_PREFIX = sizeof(API_PREFIX) / sizeof(API_PREFIX[0]);

HttpMethod router_parse_method(struct mg_str method) {
    if (mg_strcmp(method, mg_str("GET")) == 0) return HTTP_GET;
    if (mg_strcmp(method, mg_str("POST")) == 0) return HTTP_POST;
    if (mg_strcmp(method, mg_str("PUT")) == 0) return HTTP_PUT;
    if (mg_strcmp(method, mg_str("DELETE")) == 0) return HTTP_DELETE;
    if (mg_strcmp(method, mg_str("PATCH")) == 0) return HTTP_PATCH;
    if (mg_strcmp(method, mg_str("OPTIONS")) == 0) return HTTP_OPTIONS;
    return HTTP_UNKNOWN;
}

static size_t router_get_prefix_i(struct mg_str uri) {
    for (size_t i = 0; i < N_API_PREFIX; i++) {
        size_t p_len = API_PREFIX[i].size;
        if (uri.len >= p_len && strncmp(uri.buf, API_PREFIX[i].path, p_len) == 0 &&
            (uri.len == p_len || uri.buf[p_len] == '/')) {
            return i;
        }
    }
    return (size_t)-1;
}

RouteMatch router_match(struct mg_str uri, HttpMethod method) {
    RouteMatch res = {.status = 404, .handler = NULL};

    size_t prefix_i = router_get_prefix_i(uri);
    if (prefix_i == (size_t)-1) {
        log_debug("router_match: invalid path prefix: %.*s", (int)uri.len, uri.buf);
        return res;
    }

    // Slice off the "/api/v1" prefix with zero copying
    struct mg_str sub_uri = {
        .buf = uri.buf + API_PREFIX[prefix_i].size,
        .len = uri.len - API_PREFIX[prefix_i].size,
    };

    // Edge case: if request was exactly "/api/v1", treat sub_uri as "/"
    if (sub_uri.len == 0) {
        sub_uri = mg_str("/");
    }

    for (size_t i = 0; i < N_ROUTES; i++) {
        memset(res.args, 0, sizeof(res.args));

        if (mg_match(sub_uri, mg_str(ROUTES[i].path), res.args)) {
            if (ROUTES[i].methods & method) {
                res.status = 200;
                res.handler = ROUTES[i].handler;
                return res;
            }
            // Path matched, but method did not (keep checking in case another
            // entry defines the same path with a different method)
            res.status = 405;
        }
    }

    return res;
}
