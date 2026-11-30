#include "control_api/handlers.h"

#include "control_api/dto.h"
#include "devices/discovery.h"
#include "logger.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/***** SystemStatusDTO *****/

static bool SystemStatusDTO_update(SystemStatusDTO *dto) {
    if (dto == NULL) {
        return false;
    }
    dto->version = WHD_VERSION;
    dto->status = "running";
    dto->uptime = 0;
    return true;
}

char *get_system_status(void) {
    SystemStatusDTO dto = {0};

    if (!SystemStatusDTO_update(&dto)) {
        return NULL;
    }

    return SystemStatusDTO_to_json(&dto);
}

/***** DeviceDTO *****/

static bool DeviceDTO_update(DeviceDTO **dto, size_t *n_dto) {
    static const DeviceDTO DEVICE_PLACEHOLDER[] = {
        {
            .id = "A1B2C3D4E5F6",
            .name = "Living Room Speaker",
            .mac = "A1:B2:C3:D4:E5:F6",
            .ip = "192.168.1.42",
            .status = "connected",
            .battery = 87,
            .volume = 45,
            .audio =
                {
                    .sample_rate = 48000,
                    .channels = 2,
                    .bitwidth = 24,
                },
            .last_seen = "2025-11-27T10:15:30Z",
        },
        {
            .id = "0F1E2D3C4B5A",
            .name = "Kitchen Mini",
            .mac = "0F:1E:2D:3C:4B:5A",
            .ip = "2001:db8::1a2b:3c4d",
            .status = "discovered",
            .battery = -1,
            .volume = -1,
            .audio =
                {
                    .sample_rate = 44100,
                    .channels = 1,
                    .bitwidth = 16,
                },
            .last_seen = "2025-11-27T09:58:12Z",
        },
        {
            .id = "DEADBEEF0001",
            .name = "Bedroom Clock",
            .mac = "DE:AD:BE:EF:00:01",
            .ip = "192.168.1.77",
            .status = "error",
            .battery = 12,
            .volume = 80,
            .audio =
                {
                    .sample_rate = 96000,
                    .channels = 4,
                    .bitwidth = 32,
                },
            .last_seen = "2025-11-26T23:41:05Z",
        },
    };
    static const size_t N_DEVICE_PLACEHOLDER =
        sizeof(DEVICE_PLACEHOLDER) / sizeof(DEVICE_PLACEHOLDER[0]);

    if (dto == NULL || n_dto == NULL) {
        return false;
    }

    *n_dto = N_DEVICE_PLACEHOLDER;
    *dto = (DeviceDTO *)malloc(sizeof(DeviceDTO) * (*n_dto));
    if (*dto == NULL) {
        *n_dto = 0;
        log_error("malloc failed");
        return false;
    }

    memcpy(*dto, DEVICE_PLACEHOLDER, sizeof(DeviceDTO) * (*n_dto));

    return true;
}

char *get_devices_data(void) {
    DeviceDTO *dto = NULL;
    size_t n_dto = 0;

    if (!DeviceDTO_update(&dto, &n_dto)) {
        return NULL;
    }

    char *res = DeviceDTO_to_json(dto, n_dto);
    free(dto);

    return res;
}

/***** VolumeDataDTO *****/

static bool VolumeDataDTO_update(VolumeDataDTO *dto, const char *device_id) {
    if (dto == NULL || device_id == NULL) {
        return false;
    }

    int written = snprintf(dto->device_id, sizeof(dto->device_id), "%s", device_id);
    if (written < 0 || (size_t)written >= sizeof(dto->device_id)) {
        log_error("invalid device_id length");
        return false;
    }

    dto->volume = 45;
    dto->old_volume = 40;
    return true;
}

static bool VolumeDataDTO_apply(VolumeDataDTO *dto) {
    if (dto == NULL) {
        return false;
    }

    if (dto->volume < 0 || dto->volume > 100) {
        log_error("volume out of range (%d)", dto->volume);
        return false;
    }

    dto->old_volume = 45;

    return true;
}

char *get_volume_data(const char *device_id) {
    VolumeDataDTO dto = {0};

    if (!VolumeDataDTO_update(&dto, device_id)) {
        return NULL;
    }

    return VolumeDataDTO_to_json(&dto);
}

char *set_volume_data(const char *device_id, const char *json_str, size_t json_str_len) {
    VolumeDataDTO dto = {0};

    if (device_id == NULL || json_str == NULL) {
        return NULL;
    }

    if (!VolumeDataDTO_from_json(json_str, json_str_len, &dto)) {
        return NULL;
    }

    int written = snprintf(dto.device_id, sizeof(dto.device_id), "%s", device_id);
    if (written < 0 || (size_t)written >= sizeof(dto.device_id)) {
        log_error("invalid device_id length");
        return NULL;
    }

    if (!VolumeDataDTO_apply(&dto)) {
        return NULL;
    }
    return VolumeDataDTO_to_json(&dto);
}

/***** BatteryDataDTO *****/

static bool BatteryDataDTO_update(BatteryDataDTO *dto, const char *device_id) {
    if (dto == NULL || device_id == NULL) {
        return false;
    }

    int written = snprintf(dto->device_id, sizeof(dto->device_id), "%s", device_id);
    if (written < 0 || (size_t)written >= sizeof(dto->device_id)) {
        log_error("invalid device_id length");
        return false;
    }

    dto->battery = 87;
    dto->charging = true;

    return true;
}

char *get_battery_data(const char *device_id) {
    BatteryDataDTO dto = {0};

    if (!BatteryDataDTO_update(&dto, device_id)) {
        return NULL;
    }

    return BatteryDataDTO_to_json(&dto);
}

/***** DiscoveryRequestDTO *****/

bool start_discovery(const char *json_str, size_t json_str_len) {
    DiscoveryRequestDTO dto = {0};

    if (!DiscoveryRequestDTO_from_json(json_str, json_str_len, &dto)) {
        log_error("DiscoveryRequestDTO_from_json failed");
        return false;
    }

    if (!discovery_start(dto.duration)) {
        log_error("discovery_start failed");
        return false;
    }

    return true;
}

bool stop_discovery(void) {
    return discovery_stop();
}

/***** ErrorModelDTO *****/

char *get_error(ErrorModelTypes type, const IdDTO *device_id, const char *msg, size_t msg_len) {
    ErrorModelDTO dto = {0};

    dto.code = ErrorModelTypes_to_string(type);

    if (msg != NULL && msg_len > 0) {
        size_t n = msg_len;
        if (n >= sizeof(dto.message)) {
            n = sizeof(dto.message) - 1;
        }
        memcpy(dto.message, msg, n);
        dto.message[n] = '\0';
    }

    if (time(&dto.time) == (time_t)-1) {
        log_error("time() failed");
        return NULL;
    }

    if (device_id != NULL) {
        memcpy(dto.device_id, *device_id, ID_DTO_LENGTH);
    }

    return ErrorModelDTO_to_json(&dto);
}

char *get_error_fmt(ErrorModelTypes type, const IdDTO *device_id, const char *fmt, ...) {
    if (fmt == NULL) {
        log_error("fmt is NULL");
        return NULL;
    }

    char buf[ERROR_MODEL_DTO_MSG_LEN];

    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    if (n < 0) {
        log_error("vsnprintf failed");
        return NULL;
    }
    if ((size_t)n >= sizeof(buf)) {
        log_warn("message truncated (%d >= %zu)", n, sizeof(buf));
        n = (int)(sizeof(buf) - 1);
    }

    return get_error(type, device_id, buf, (size_t)n);
}
