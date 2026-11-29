#include "control_api/router.h"

#include "logger.h"

#include <mongoose.h>
#include <string.h>

#define DEVICE_ID_BUF_SIZE (64U)

#define reply_error(conn, code, code_str, msg)                                                  \
    do {                                                                                        \
        mg_http_reply((conn), (code), JSON_HDR, "{\"code\":\"%s\",\"msg\":\"%s\"}", (code_str), \
                      (msg));                                                                   \
    } while (0)

#define reply_ok(conn)                        \
    do {                                      \
        mg_http_reply((conn), 200, NULL, ""); \
    } while (0)

static bool get_device_id(char *device_id, const struct mg_str arg) {
    if (arg.len == 0 || arg.len >= sizeof(device_id)) {
        return false;
    }
    snprintf(device_id, DEVICE_ID_BUF_SIZE - 1, "%.*s", (int)arg.len, arg.buf);
    return true;
}

static bool system_status_handler(struct mg_connection *c, struct mg_http_message *hm,
                                  const struct mg_str *args) {
    (void)hm;
    (void)args;

    const char *resp = "{\"version\":\"" WHD_VERSION "\",\"status\":\"running\",\"uptime\":0}\n";
    mg_http_reply(c, 200, JSON_HDR, "%s", resp);
    return true;
}

static bool devices_handler(struct mg_connection *c, struct mg_http_message *hm,
                            const struct mg_str *args) {
    (void)hm;
    (void)args;

    static const char *resp =
        "[{\"id\":\"A1B2C3D4E5F6\",\"name\":\"Living Room "
        "Speaker\",\"mac\":\"A1:B2:C3:D4:E5:F6\",\"ip\":\"192.168.1.42\",\"status\":\"connected\","
        "\"battery\":87,\"volume\":45,\"audio_params\":{\"sample_rate\":48000,\"channels\":2,\"bit_"
        "width\":24},\"last_seen\":\"2025-11-27T10:15:30Z\"},{\"id\":\"0F1E2D3C4B5A\",\"name\":"
        "\"Kitchen "
        "Mini\",\"mac\":\"0F:1E:2D:3C:4B:5A\",\"ip\":\"2001:db8::1a2b:3c4d\",\"status\":"
        "\"discovered\",\"battery\":null,\"volume\":null,\"audio_params\":{\"sample_rate\":44100,"
        "\"channels\":1,\"bit_width\":16},\"last_seen\":\"2025-11-27T09:58:12Z\"},{\"id\":"
        "\"DEADBEEF0001\",\"name\":\"Bedroom "
        "Clock\",\"mac\":\"DE:AD:BE:EF:00:01\",\"ip\":\"192.168.1.77\",\"status\":\"error\","
        "\"battery\":12,\"volume\":80,\"audio_params\":{\"sample_rate\":96000,\"channels\":4,\"bit_"
        "width\":32},\"last_seen\":\"2025-11-26T23:41:05Z\"}]";

    mg_http_reply(c, 200, JSON_HDR, "%s", resp);

    return true;
}

static bool devices_discovery_start_handler(struct mg_connection *c, struct mg_http_message *hm,
                                            const struct mg_str *args) {
    (void)hm;
    (void)args;
    log_info("devices_discovery_start_handler: Discovery start request");
    reply_ok(c);
    return true;
}

static bool devices_discovery_stop_handler(struct mg_connection *c, struct mg_http_message *hm,
                                           const struct mg_str *args) {
    (void)hm;
    (void)args;
    log_info("devices_discovery_start_handler: Discovery stop request");
    reply_ok(c);
    return true;
}

static bool devices_connect_handler(struct mg_connection *c, struct mg_http_message *hm,
                                    const struct mg_str *args) {
    (void)hm;
    char device_id[DEVICE_ID_BUF_SIZE];

    if (!get_device_id(device_id, args[0])) {
        reply_error(c, 400, "INVALID_DEVICE_ID", "Invalid device id");
        return false;
    }

    log_info("Connecting to device '%s'", device_id);

    // NOTE: Call your domain/hardware logic here...
    bool ok = true;

    if (!ok) {
        reply_error(c, 502, "INTERNAL_ERROR", "");
        // mg_http_reply(c, 502, JSON_HDR, "{\"code\":\"INTERNAL_ERROR\",\"device_id\":\"%s\"}\n",
        //               device_id);
        return false;
    }

    reply_ok(c);
    return true;
}

static bool devices_disconnect_handler(struct mg_connection *c, struct mg_http_message *hm,
                                       const struct mg_str *args) {
    (void)hm;
    char device_id[DEVICE_ID_BUF_SIZE];

    if (!get_device_id(device_id, args[0])) {
        reply_error(c, 400, "INVALID_DEVICE_ID", "Invalid device id");
        return false;
    }

    log_info("Disconnecting from device '%s'", device_id);

    // NOTE: Call your domain/hardware logic here...
    bool ok = true;

    if (!ok) {
        reply_error(c, 502, "INTERNAL_ERROR", "");
        // mg_http_reply(c, 502, JSON_HDR, "{\"code\":\"INTERNAL_ERROR\",\"device_id\":\"%s\"}\n",
        //               device_id);
        return false;
    }

    reply_ok(c);
    return true;
}

static bool devices_battery_handler(struct mg_connection *c, struct mg_http_message *hm,
                                    const struct mg_str *args) {
    (void)hm;
    char device_id[DEVICE_ID_BUF_SIZE];

    if (!get_device_id(device_id, args[0])) {
        reply_error(c, 400, "INVALID_DEVICE_ID", "Invalid device id");
        return false;
    }

    log_info("Requesting battery data from device '%s'", device_id);

    // NOTE: Call your domain/hardware logic here...
    bool ok = true;

    if (!ok) {
        reply_error(c, 502, "INTERNAL_ERROR", "");
        // mg_http_reply(c, 502, JSON_HDR, "{\"code\":\"INTERNAL_ERROR\",\"device_id\":\"%s\"}\n",
        //               device_id);
        return false;
    }

    const char *resp = "{\"level\":100,\"charging\":false}";
    mg_http_reply(c, 200, JSON_HDR, "%s", resp);

    return true;
}

static bool devices_volume_get_handler(struct mg_connection *c, struct mg_http_message *hm,
                                       const struct mg_str *args) {
    (void)hm;
    char device_id[DEVICE_ID_BUF_SIZE];

    if (!get_device_id(device_id, args[0])) {
        reply_error(c, 400, "INVALID_DEVICE_ID", "Invalid device id");
        return false;
    }

    log_info("Requesting volume data from device '%s'", device_id);

    // NOTE: Call your domain/hardware logic here...
    bool ok = true;

    if (!ok) {
        reply_error(c, 502, "INTERNAL_ERROR", "");
        // mg_http_reply(c, 502, JSON_HDR, "{\"code\":\"INTERNAL_ERROR\",\"device_id\":\"%s\"}\n",
        //               device_id);
        return false;
    }

    const char *resp = "{\"level\":100}";
    mg_http_reply(c, 200, JSON_HDR, "%s", resp);

    return true;
}

static bool devices_volume_put_handler(struct mg_connection *c, struct mg_http_message *hm,
                                       const struct mg_str *args) {
    (void)hm;
    char device_id[DEVICE_ID_BUF_SIZE];

    if (!get_device_id(device_id, args[0])) {
        reply_error(c, 400, "INVALID_DEVICE_ID", "Invalid device id");
        return false;
    }

    int level = mg_json_get_long(hm->body, "$.level", 100);
    if (level < 0 || level > 100) {
        reply_error(c, 400, "INVALID_ARGUMENT", "Field 'level' must be between 0 and 100");
        log_warn("devices_volume_put_handler: Field 'level' must be between 0 and 100 (%d)", level);
        return false;
    }
    log_info("Updating volume data for device '%s', new level: %d", device_id, level);

    // NOTE: Call your domain/hardware logic here...
    bool ok = true;

    if (!ok) {
        reply_error(c, 502, "INTERNAL_ERROR", "");
        // mg_http_reply(c, 502, JSON_HDR, "{\"code\":\"INTERNAL_ERROR\",\"device_id\":\"%s\"}\n",
        //               device_id);
        return false;
    }

    const char *resp = "{\"level\":100}";
    mg_http_reply(c, 200, JSON_HDR, "%s", resp);

    return true;
}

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
