#include "control_api/dto.h"

#include "logger.h"

#include <cJSON.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/************************************************
 * SystemStatusDTO *
 ************************************************/

char *SystemStatusDTO_to_json(const SystemStatusDTO *dto) {
    if (dto == NULL) {
        log_error("dto is NULL");
        return NULL;
    }

    cJSON *json = cJSON_CreateObject();
    if (json == NULL) {
        log_error("failed to create object");
        return NULL;
    }

    if (cJSON_AddStringToObject(json, "version", dto->version) == NULL ||
        cJSON_AddStringToObject(json, "status", dto->status) == NULL ||
        cJSON_AddNumberToObject(json, "uptime", dto->uptime) == NULL) {
        log_error("failed to add fields");
        cJSON_Delete(json);
        return NULL;
    }

    char *string = cJSON_PrintUnformatted(json);
    if (string == NULL) {
        log_error("failed to print JSON");
    }

    cJSON_Delete(json);
    return string;
}

/************************************************
 * IdDTO *
 ************************************************/

static bool IdDTO_is_empty(const IdDTO *id) {
    for (size_t i = 0; i < ID_DTO_LENGTH; ++i) {
        if ((*id)[i] != '\0') return false;
    }
    return true;
}

/************************************************
 * DeviceDTO *
 ************************************************/

static cJSON *DeviceDTO_to_cjson(const DeviceDTO *dto) {
    if (dto == NULL) {
        return NULL;
    }

    cJSON *obj = cJSON_CreateObject();
    if (obj == NULL) {
        return NULL;
    }

    if (cJSON_AddStringToObject(obj, "id", dto->id) == NULL ||
        cJSON_AddStringToObject(obj, "name", dto->name) == NULL ||
        cJSON_AddStringToObject(obj, "mac", dto->mac) == NULL ||
        cJSON_AddStringToObject(obj, "ip", dto->ip) == NULL ||
        cJSON_AddStringToObject(obj, "status", dto->status) == NULL ||
        cJSON_AddNumberToObject(obj, "battery", dto->battery) == NULL ||
        cJSON_AddNumberToObject(obj, "volume", dto->volume) == NULL ||
        cJSON_AddStringToObject(obj, "last_seen", dto->last_seen) == NULL) {
        cJSON_Delete(obj);
        return NULL;
    }

    cJSON *audio = cJSON_AddObjectToObject(obj, "audio");
    if (audio == NULL ||
        cJSON_AddNumberToObject(audio, "sample_rate", dto->audio.sample_rate) == NULL ||
        cJSON_AddNumberToObject(audio, "channels", dto->audio.channels) == NULL ||
        cJSON_AddNumberToObject(audio, "bitwidth", dto->audio.bitwidth) == NULL) {
        cJSON_Delete(obj);
        return NULL;
    }

    return obj;
}

char *DeviceDTO_to_json(const DeviceDTO *dto, size_t n_dto) {
    if (dto == NULL && n_dto > 0) {
        log_error("dto is NULL");
        return NULL;
    }

    cJSON *array = cJSON_CreateArray();
    if (array == NULL) {
        log_error("failed to create array");
        return NULL;
    }

    for (size_t i = 0; i < n_dto; i++) {
        cJSON *item = DeviceDTO_to_cjson(&dto[i]);
        if (item == NULL) {
            log_error("failed to serialize item");
            cJSON_Delete(array);
            return NULL;
        }

        if (!cJSON_AddItemToArray(array, item)) {
            log_error("failed to add item to array");
            cJSON_Delete(item);
            cJSON_Delete(array);
            return NULL;
        }
    }

    char *string = cJSON_PrintUnformatted(array);
    if (string == NULL) {
        log_error("failed to print JSON");
    }

    cJSON_Delete(array);
    return string;
}

/************************************************
 * VolumeDataDTO *
 ************************************************/

char *VolumeDataDTO_to_json(const VolumeDataDTO *dto) {
    if (dto == NULL) {
        log_error("dto is NULL");
        return NULL;
    }

    cJSON *json = cJSON_CreateObject();
    if (json == NULL) {
        log_error("failed to create object");
        return NULL;
    }

    if (cJSON_AddStringToObject(json, "device_id", dto->device_id) == NULL ||
        cJSON_AddNumberToObject(json, "volume", dto->volume) == NULL ||
        cJSON_AddNumberToObject(json, "old_volume", dto->old_volume) == NULL) {
        log_error("failed to add fields");
        cJSON_Delete(json);
        return NULL;
    }

    char *string = cJSON_PrintUnformatted(json);
    if (string == NULL) {
        log_error("failed to print JSON");
    }

    cJSON_Delete(json);
    return string;
}

bool VolumeDataDTO_from_json(const char *json_str, size_t len, VolumeDataDTO *dto) {
    if (json_str == NULL || len == 0 || dto == NULL) {
        log_error("invalid arguments");
        return false;
    }

    memset(dto, 0, sizeof(*dto));
    cJSON *json = NULL;
    if (len == (size_t)-1) {
        json = cJSON_Parse(json_str);
    } else {
        json = cJSON_ParseWithLength(json_str, len);
    }

    if (!cJSON_IsObject(json)) {
        log_error("invalid JSON object");
        cJSON_Delete(json);
        return false;
    }

    const cJSON *volume = cJSON_GetObjectItemCaseSensitive(json, "volume");
    if (!cJSON_IsNumber(volume)) {
        log_error("invalid volume");
        cJSON_Delete(json);
        return false;
    }
    dto->volume = volume->valueint;

    cJSON_Delete(json);
    return true;
}

/************************************************
 * BatteryDataDTO *
 ************************************************/

char *BatteryDataDTO_to_json(const BatteryDataDTO *dto) {
    if (dto == NULL) {
        log_error("dto is NULL");
        return NULL;
    }

    cJSON *json = cJSON_CreateObject();
    if (json == NULL) {
        log_error("failed to create object");
        return NULL;
    }

    if (cJSON_AddStringToObject(json, "device_id", dto->device_id) == NULL ||
        cJSON_AddNumberToObject(json, "battery", dto->battery) == NULL ||
        cJSON_AddBoolToObject(json, "charging", (cJSON_bool)dto->charging) == NULL) {
        log_error("failed to add fields");
        cJSON_Delete(json);
        return NULL;
    }

    char *string = cJSON_PrintUnformatted(json);
    if (string == NULL) {
        log_error("failed to print JSON");
    }

    cJSON_Delete(json);
    return string;
}

/************************************************
 * DiscoveryDTO *
 ************************************************/

bool DiscoveryRequestDTO_from_json(const char *json_str, size_t len, DiscoveryRequestDTO *dto) {
    if (json_str == NULL || len == 0 || dto == NULL) {
        log_error("invalid arguments");
        return false;
    }

    memset(dto, 0, sizeof(*dto));
    cJSON *json = NULL;
    if (len == (size_t)-1) {
        json = cJSON_Parse(json_str);
    } else {
        json = cJSON_ParseWithLength(json_str, len);
    }

    if (!cJSON_IsObject(json)) {
        log_error("invalid JSON object");
        cJSON_Delete(json);
        return false;
    }

    const cJSON *volume = cJSON_GetObjectItemCaseSensitive(json, "duration");
    if (!cJSON_IsNumber(volume)) {
        log_error("invalid volume");
        cJSON_Delete(json);
        return false;
    }
    dto->duration = volume->valueint;

    cJSON_Delete(json);
    return true;
}

/************************************************
 * ErrorModel DTO *
 ************************************************/

bool format_iso8601_utc(time_t t, char *buf, size_t buf_size) {
    struct tm tm_utc;
    if (gmtime_r(&t, &tm_utc) == NULL) {
        return false;
    }
    /* "YYYY-MM-DDTHH:MM:SSZ" = 20 symbols + NUL */
    const size_t n = strftime(buf, buf_size, "%Y-%m-%dT%H:%M:%SZ", &tm_utc);
    return n != 0;
}

const char *ErrorModelTypes_to_string(ErrorModelTypes type) {
    switch (type) {
        case ERROR_MODEL_OK:
            return "OK";
        case DISCOVERY_ALREADY_RUNNING:
            return "DISCOVERY_ALREADY_RUNNING";
        case DISCOVERY_NOT_RUNNING:
            return "DISCOVERY_NOT_RUNNING";
        case INVALID_DEVICE_ID:
            return "INVALID_DEVICE_ID";
        case DEVICE_NOT_FOUND:
            return "DEVICE_NOT_FOUND";
        case DEVICE_ALREADY_CONNECTED:
            return "DEVICE_ALREADY_CONNECTED";
        case DEVICE_NOT_CONNECTED:
            return "DEVICE_NOT_CONNECTED";
        case INTERNAL_ERROR:
            return "INTERNAL_ERROR";
        case UNKNOWN_ERROR:
            return "UNKNOWN_ERROR";
    }
    return "UNKNOWN_ERROR";
}

char *ErrorModelDTO_to_json(const ErrorModelDTO *dto) {
    if (dto == NULL) {
        log_error("dto is NULL");
        return NULL;
    }
    /* code and message: required */
    if (dto->code == NULL) {
        log_error("code is NULL");
        return NULL;
    }

    cJSON *json = cJSON_CreateObject();
    if (json == NULL) {
        log_error("failed to create object");
        return NULL;
    }
    if (cJSON_AddStringToObject(json, "code", dto->code) == NULL ||
        cJSON_AddStringToObject(json, "message", dto->message) == NULL) {
        log_error("failed to add required fields");
        cJSON_Delete(json);
        return NULL;
    }

    /* timestamp optional */
    if (dto->time != (time_t)0) {
        char timestamp[32];
        if (!format_iso8601_utc(dto->time, timestamp, sizeof(timestamp))) {
            log_error("failed to format timestamp");
            cJSON_Delete(json);
            return NULL;
        }
        if (cJSON_AddStringToObject(json, "timestamp", timestamp) == NULL) {
            log_error("failed to add timestamp");
            cJSON_Delete(json);
            return NULL;
        }
    }

    /* device_id optional */
    if (!IdDTO_is_empty(&dto->device_id)) {
        char id_buf[ID_DTO_LENGTH + 1];
        memcpy(id_buf, dto->device_id, ID_DTO_LENGTH);
        id_buf[ID_DTO_LENGTH] = '\0';

        if (cJSON_AddStringToObject(json, "device_id", id_buf) == NULL) {
            log_error("failed to add device_id");
            cJSON_Delete(json);
            return NULL;
        }
    }

    char *string = cJSON_PrintUnformatted(json);
    if (string == NULL) {
        log_error("failed to print JSON");
    }

    cJSON_Delete(json);
    return string;
}
