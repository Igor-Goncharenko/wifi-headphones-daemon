#ifndef WHD_CONTROL_API_HANDLERS_H
#define WHD_CONTROL_API_HANDLERS_H

#include "control_api/dto.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

/************************************************
 * All functions return json string that should be freed.
 ************************************************/

char *get_system_status(void);
char *get_devices_data(void);
char *get_volume_data(const char *device_id);
char *get_battery_data(const char *device_id);
char *set_volume_data(const char *device_id, const char *json_str, size_t json_str_len);

bool start_discovery(const char *json_str, size_t json_str_len);
bool stop_discovery(void);

char *get_error(ErrorModelTypes type, const IdDTO *device_id, const char *msg, size_t msg_len);
char *get_error_fmt(ErrorModelTypes type, const IdDTO *device_id, const char *fmt, ...);

#endif /* WHD_CONTROL_API_HANDLERS_H */
