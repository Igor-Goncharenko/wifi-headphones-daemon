#include "control_api/router.h"

#include "control_api/dto.h"
#include "control_api/handlers.h"
#include "logger.h"

#include <mongoose.h>
#include <string.h>

#define reply_error(conn, code, type, device_id, ...)                                             \
    do {                                                                                          \
        char *_resp = get_error_fmt((type), (device_id), __VA_ARGS__);                            \
        if (_resp == NULL) {                                                                      \
            log_error("reply_error: get_error failed");                                           \
            mg_http_reply((conn), 500, JSON_HDR,                                                  \
                          "{\"code\":\"INTERNAL_ERROR\",\"message\":\"Failed to respond with an " \
                          "appropriate error message\"}");                                        \
        } else {                                                                                  \
            mg_http_reply((conn), (code), JSON_HDR, "%s", _resp);                                 \
            free(_resp);                                                                          \
        }                                                                                         \
    } while (0)

#define reply_ok(conn, device_id, ...) \
    reply_error((conn), 200, ERROR_MODEL_OK, (device_id), __VA_ARGS__)

#define reply_discovery_already_running(conn, device_id, ...) \
    reply_error((conn), 409, DISCOVERY_ALREADY_RUNNING, (device_id), __VA_ARGS__)

#define reply_discovery_not_running(conn, device_id, ...) \
    reply_error((conn), 409, DISCOVERY_NOT_RUNNING, (device_id), __VA_ARGS__)

#define reply_invalid_device_id(conn, device_id, ...) \
    reply_error((conn), 400, INVALID_DEVICE_ID, (device_id), __VA_ARGS__)

#define reply_device_not_found(conn, device_id, ...) \
    reply_error((conn), 404, DEVICE_NOT_FOUND, (device_id), __VA_ARGS__)

#define reply_device_already_connected(conn, device_id, ...) \
    reply_error((conn), 409, DEVICE_ALREADY_CONNECTED, (device_id), __VA_ARGS__)

#define reply_device_not_connected(conn, device_id, ...) \
    reply_error((conn), 409, DEVICE_NOT_CONNECTED, (device_id), __VA_ARGS__)

#define reply_internal_error(conn, device_id, ...) \
    reply_error((conn), 500, INTERNAL_ERROR, (device_id), __VA_ARGS__)

#define reply_unknown_error(conn, device_id, ...) \
    reply_error((conn), 500, UNKNOWN_ERROR, (device_id), __VA_ARGS__)

// static void reply_error(struct mg_connection *c, int code, ErrorModelTypes type,
//                         const IdDTO *device_id, const char *msg, size_t msg_len) {
//     char *resp = get_error(type, device_id, msg, msg_len);
//     if (resp == NULL) {
//         log_error("reply_error: get_error failed");
//         return;
//     }
//     mg_http_reply(c, code, JSON_HDR, "%s", resp);
//     free(resp);
// }

// Gets device id from uri
static bool get_device_id(IdDTO device_id, const struct mg_str arg) {
    if (arg.len == 0 || arg.len >= ID_DTO_LENGTH) {
        return false;
    }
    snprintf(device_id, ID_DTO_LENGTH - 1, "%.*s", (int)arg.len, arg.buf);
    return true;
}

/************************************************
 * Handlers *
 ************************************************/

static bool system_status_handler(struct mg_connection *c, struct mg_http_message *hm,
                                  const struct mg_str *args) {
    (void)hm;
    (void)args;

    char *resp = get_system_status();
    if (resp == NULL) {
        log_error("system_status_handler: get_system_status failed");
        reply_internal_error(c, NULL, "system_status_handler: get_system_status failed");
        return false;
    }

    mg_http_reply(c, 200, JSON_HDR, "%s", resp);
    free(resp);

    return true;
}

static bool devices_handler(struct mg_connection *c, struct mg_http_message *hm,
                            const struct mg_str *args) {
    (void)hm;
    (void)args;

    char *resp = get_devices_data();
    if (resp == NULL) {
        log_error("devices_handler: get_devices_data failed");
        reply_internal_error(c, NULL, "devices_handler: get_devices_data failed");
        return false;
    }

    mg_http_reply(c, 200, JSON_HDR, "%s", resp);
    free(resp);

    return true;
}

static bool devices_discovery_start_handler(struct mg_connection *c, struct mg_http_message *hm,
                                            const struct mg_str *args) {
    (void)hm;
    (void)args;
    log_info("devices_discovery_start_handler: Discovery start request");
    reply_ok(c, NULL, "Discovery started");
    return true;
}

static bool devices_discovery_stop_handler(struct mg_connection *c, struct mg_http_message *hm,
                                           const struct mg_str *args) {
    (void)hm;
    (void)args;
    log_info("devices_discovery_start_handler: Discovery stop request");
    reply_ok(c, NULL, "Discovery stopped");
    return true;
}

static bool devices_connect_handler(struct mg_connection *c, struct mg_http_message *hm,
                                    const struct mg_str *args) {
    (void)hm;
    IdDTO device_id;

    if (!get_device_id(device_id, args[0])) {
        reply_invalid_device_id(c, NULL, "Invalid device id");
        return false;
    }

    log_info("Connecting to device '%s'", device_id);

    // NOTE: Call your domain/hardware logic here...
    bool ok = true;

    if (!ok) {
        reply_internal_error(c, &device_id, "");
        return false;
    }

    reply_ok(c, &device_id, "");
    return true;
}

static bool devices_disconnect_handler(struct mg_connection *c, struct mg_http_message *hm,
                                       const struct mg_str *args) {
    (void)hm;
    IdDTO device_id;

    if (!get_device_id(device_id, args[0])) {
        reply_invalid_device_id(c, NULL, "Invalid device id");
        return false;
    }

    log_info("Disconnecting from device '%s'", device_id);

    // NOTE: Call your domain/hardware logic here...
    bool ok = true;

    if (!ok) {
        reply_internal_error(c, &device_id, "");
        return false;
    }

    reply_ok(c, &device_id, "");
    return true;
}

static bool devices_battery_handler(struct mg_connection *c, struct mg_http_message *hm,
                                    const struct mg_str *args) {
    (void)hm;
    IdDTO device_id;

    if (!get_device_id(device_id, args[0])) {
        reply_invalid_device_id(c, NULL, "Invalid device id");
        return false;
    }

    log_info("Requesting battery data from device '%s'", device_id);

    char *resp = get_battery_data(device_id);
    if (resp == NULL) {
        reply_internal_error(c, &device_id, "");
        return false;
    }

    mg_http_reply(c, 200, JSON_HDR, "%s", resp);
    free(resp);

    return true;
}

static bool devices_volume_get_handler(struct mg_connection *c, struct mg_http_message *hm,
                                       const struct mg_str *args) {
    (void)hm;
    IdDTO device_id;

    if (!get_device_id(device_id, args[0])) {
        reply_invalid_device_id(c, NULL, "Invalid device id");
        return false;
    }

    log_info("Requesting volume data from device '%s'", device_id);
    char *resp = get_volume_data(device_id);
    if (resp == NULL) {
        reply_internal_error(c, &device_id, "");
        return false;
    }

    mg_http_reply(c, 200, JSON_HDR, "%s", resp);
    free(resp);

    return true;
}

static bool devices_volume_put_handler(struct mg_connection *c, struct mg_http_message *hm,
                                       const struct mg_str *args) {
    (void)hm;
    IdDTO device_id;

    if (!get_device_id(device_id, args[0])) {
        reply_invalid_device_id(c, NULL, "Invalid device id");
        return false;
    }

    char *resp = set_volume_data(device_id, hm->body.buf, hm->body.len);

    log_info("Updating volume data for device '%s'", device_id);
    if (resp == NULL) {
        reply_internal_error(c, &device_id, "");
        return false;
    }

    mg_http_reply(c, 200, JSON_HDR, "%s", resp);
    free(resp);

    return true;
}

/************************************************
 * Router *
 ************************************************/

static const Route ROUTES[] = {
    /* /system */
    {
        .methods = HTTP_GET,
        .path = "/system/status",
        .handler = system_status_handler,
    },
    /* /devices */
    {
        .methods = HTTP_GET,
        .path = "/devices",
        .handler = devices_handler,
    },
    {
        .methods = HTTP_POST,
        .path = "/devices/discovery/start",
        .handler = devices_discovery_start_handler,
    },
    {
        .methods = HTTP_POST,
        .path = "/devices/discovery/stop",
        .handler = devices_discovery_stop_handler,
    },
    {
        .methods = HTTP_POST,
        .path = "/devices/*/connect",
        .handler = devices_connect_handler,
    },
    {
        .methods = HTTP_POST,
        .path = "/devices/*/disconnect",
        .handler = devices_disconnect_handler,
    },
    {
        .methods = HTTP_GET,
        .path = "/devices/*/battery",
        .handler = devices_battery_handler,
    },
    {
        .methods = HTTP_GET,
        .path = "/devices/*/volume",
        .handler = devices_volume_get_handler,
    },
    {
        .methods = HTTP_PUT,
        .path = "/devices/*/volume",
        .handler = devices_volume_put_handler,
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

/************************************************
 * Router functions *
 ************************************************/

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

/************************************************
 * API Functions *
 ************************************************/

HttpMethod router_parse_method(struct mg_str method) {
    if (mg_strcmp(method, mg_str("GET")) == 0) return HTTP_GET;
    if (mg_strcmp(method, mg_str("POST")) == 0) return HTTP_POST;
    if (mg_strcmp(method, mg_str("PUT")) == 0) return HTTP_PUT;
    if (mg_strcmp(method, mg_str("DELETE")) == 0) return HTTP_DELETE;
    if (mg_strcmp(method, mg_str("PATCH")) == 0) return HTTP_PATCH;
    if (mg_strcmp(method, mg_str("OPTIONS")) == 0) return HTTP_OPTIONS;
    return HTTP_UNKNOWN;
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
