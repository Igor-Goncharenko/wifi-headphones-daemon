#ifndef WHD_CONTROL_API_DTO_H
#define WHD_CONTROL_API_DTO_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

/************************************************
 * SystemStatusDTO *
 ************************************************/

typedef struct SystemStatusDTO {
    const char *version;
    const char *status;
    int uptime;
} SystemStatusDTO;

/************************************************
 * DeviceDTO *
 ************************************************/

typedef int LevelDTO;

// pattern: '^[0-9A-Fa-f]{12}$'
// MAC address without colons
#define ID_DTO_LENGTH (13U)
typedef char IdDTO[ID_DTO_LENGTH];

#define DEVICE_NAME_LENGTH (64U)

typedef struct AudioDTO {
    int sample_rate;
    int channels;
    int bitwidth;
} AudioDTO;

typedef struct DeviceDTO {
    IdDTO id;
    char name[DEVICE_NAME_LENGTH];
    char mac[32];
    char ip[32];
    const char *status;
    LevelDTO battery;
    LevelDTO volume;
    AudioDTO audio;
    char last_seen[32];
} DeviceDTO;

/************************************************
 * VolumeDataDTO *
 ************************************************/

typedef struct VolumeDataDTO {
    IdDTO device_id;
    LevelDTO volume;
    LevelDTO old_volume;
} VolumeDataDTO;

/************************************************
 * BatteryDataDTO *
 ************************************************/

typedef struct BatteryDataDTO {
    IdDTO device_id;
    LevelDTO battery;
    bool charging;
} BatteryDataDTO;

/************************************************
 * ErrorModel DTO *
 ************************************************/

#define ERROR_MODEL_DTO_MSG_LEN (128U)

typedef enum ErrorModelTypes {
    ERROR_MODEL_OK,
    DISCOVERY_ALREADY_RUNNING,
    DISCOVERY_NOT_RUNNING,
    INVALID_DEVICE_ID,
    DEVICE_NOT_FOUND,
    DEVICE_ALREADY_CONNECTED,
    DEVICE_NOT_CONNECTED,
    INTERNAL_ERROR,
    UNKNOWN_ERROR,
} ErrorModelTypes;

typedef struct ErrorModelDTO {
    const char *code;
    char message[ERROR_MODEL_DTO_MSG_LEN];
    time_t time;
    char time_str[32];
    IdDTO device_id;
} ErrorModelDTO;

/************************************************
 * DiscoveryDTO *
 ************************************************/

typedef struct DiscoveryRequestDTO {
    int duration; /* Discovery duration in seconds: from 1 to 30 */
} DiscoveryRequestDTO;

/************************************************
 * Functions *
 ************************************************/

char *SystemStatusDTO_to_json(const SystemStatusDTO *dto);

char *DeviceDTO_to_json(const DeviceDTO *dto, size_t n_dto);

char *VolumeDataDTO_to_json(const VolumeDataDTO *dto);
bool VolumeDataDTO_from_json(const char *json_str, size_t len, VolumeDataDTO *dto);

char *BatteryDataDTO_to_json(const BatteryDataDTO *dto);

bool DiscoveryRequestDTO_from_json(const char *json_str, size_t len, DiscoveryRequestDTO *dto);

const char *ErrorModelTypes_to_string(ErrorModelTypes type);
bool format_iso8601_utc(time_t t, char *buf, size_t buf_size);
char *ErrorModelDTO_to_json(const ErrorModelDTO *dto);

#endif /* WHD_CONTROL_API_DTO_H */
