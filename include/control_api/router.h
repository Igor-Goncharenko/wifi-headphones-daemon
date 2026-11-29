#ifndef WHD_CONTROL_API_ROUTER_H
#define WHD_CONTROL_API_ROUTER_H

#include <mongoose.h>
#include <stdbool.h>
#include <stddef.h>

#define JSON_HDR "Content-Type: application/json\r\n"

typedef enum HttpMethod {
    HTTP_UNKNOWN = 0U,
    HTTP_GET = (1U << 0U),
    HTTP_POST = (1U << 1U),
    HTTP_PUT = (1U << 2U),
    HTTP_DELETE = (1U << 3U),
    HTTP_PATCH = (1U << 4U),
    HTTP_OPTIONS = (1U << 5U),
} HttpMethod;

typedef bool (*RouteHandler)(struct mg_connection *c, struct mg_http_message *hm,
                             const struct mg_str *args);

typedef struct RoutePrefix {
    const char *path;
    size_t size;
} RoutePrefix;

typedef struct Route {
    unsigned methods;
    const char *path;
    RouteHandler handler;
} Route;

#define ROUTER_MAX_ARGS 4

typedef struct RouteMatch {
    int status;  // 200 if matched, 404 Not Found, or 405 Method Not Allowed
    RouteHandler handler;
    struct mg_str args[ROUTER_MAX_ARGS];
} RouteMatch;

HttpMethod router_parse_method(struct mg_str method);
RouteMatch router_match(struct mg_str uri, HttpMethod method);

#endif /* WHD_CONTROL_API_ROUTER_H */
