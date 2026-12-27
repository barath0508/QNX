#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "common.h"
#include "error_codes.h"
#include "sensor_data.h"
#include "protocol.h"

uint64_t common_monotonic_ns(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0ULL;
    }
    return ((uint64_t)ts.tv_sec * NS_PER_SEC) + (uint64_t)ts.tv_nsec;
}

int common_sleep_ms(uint32_t ms)
{
    struct timespec req;
    struct timespec rem;

    req.tv_sec = (time_t)(ms / 1000U);
    req.tv_nsec = (long)((ms % 1000U) * NS_PER_MS);

    while (nanosleep(&req, &rem) == -1) {
        if (errno == EINTR) {
            req = rem;
            continue;
        }
        return -1;
    }
    return 0;
}

uint32_t common_crc32(const void *data, size_t len)
{
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFFU;
    size_t i;
    int bit;

    if (data == NULL && len > 0U) {
        return 0U;
    }

    for (i = 0U; i < len; ++i) {
        crc ^= (uint32_t)bytes[i];
        for (bit = 0; bit < 8; ++bit) {
            if ((crc & 1U) != 0U) {
                crc = (crc >> 1U) ^ 0xEDB88320U;
            } else {
                crc >>= 1U;
            }
        }
    }
    return ~crc;
}

const char *agg_error_to_str(agg_error_t err)
{
    switch (err) {
    case ERR_OK:                   return "ERR_OK";
    case ERR_INVALID_ARG:          return "ERR_INVALID_ARG";
    case ERR_OUT_OF_MEMORY:        return "ERR_OUT_OF_MEMORY";
    case ERR_INVALID_MSG_MAGIC:    return "ERR_INVALID_MSG_MAGIC";
    case ERR_INVALID_MSG_VERSION:  return "ERR_INVALID_MSG_VERSION";
    case ERR_INVALID_MSG_TYPE:     return "ERR_INVALID_MSG_TYPE";
    case ERR_INVALID_PAYLOAD_SIZE: return "ERR_INVALID_PAYLOAD_SIZE";
    case ERR_INVALID_SAMPLE_COUNT: return "ERR_INVALID_SAMPLE_COUNT";
    case ERR_INVALID_THRESHOLD:    return "ERR_INVALID_THRESHOLD";
    case ERR_INVALID_WINDOW:       return "ERR_INVALID_WINDOW";
    case ERR_CHECKSUM_MISMATCH:    return "ERR_CHECKSUM_MISMATCH";
    case ERR_CONNECT_FAILED:       return "ERR_CONNECT_FAILED";
    case ERR_CONNECT_TIMEOUT:      return "ERR_CONNECT_TIMEOUT";
    case ERR_IPC_SEND_FAILED:      return "ERR_IPC_SEND_FAILED";
    case ERR_IPC_RECV_FAILED:      return "ERR_IPC_RECV_FAILED";
    case ERR_IPC_REPLY_FAILED:     return "ERR_IPC_REPLY_FAILED";
    case ERR_IPC_READ_FAILED:      return "ERR_IPC_READ_FAILED";
    case ERR_EVENT_REGISTER_FAIL:  return "ERR_EVENT_REGISTER_FAIL";
    case ERR_EVENT_VERIFY_FAIL:    return "ERR_EVENT_VERIFY_FAIL";
    case ERR_EVENT_DELIVER_FAIL:   return "ERR_EVENT_DELIVER_FAIL";
    case ERR_NOTIFY_TIMEOUT:       return "ERR_NOTIFY_TIMEOUT";
    case ERR_STALE_NOTIFICATION:   return "ERR_STALE_NOTIFICATION";
    case ERR_THREAD_POOL_FAIL:     return "ERR_THREAD_POOL_FAIL";
    case ERR_WORKER_FAILED:        return "ERR_WORKER_FAILED";
    case ERR_QUEUE_FULL:           return "ERR_QUEUE_FULL";
    case ERR_JOB_NOT_FOUND:        return "ERR_JOB_NOT_FOUND";
    case ERR_JOB_NOT_READY:        return "ERR_JOB_NOT_READY";
    case ERR_ACCESS_DENIED:        return "ERR_ACCESS_DENIED";
    case ERR_SHUTDOWN:             return "ERR_SHUTDOWN";
    default:                       return "ERR_UNKNOWN";
    }
}

void sensor_thresholds_init_default(sensor_thresholds_t *thresholds)
{
    if (thresholds == NULL) {
        return;
    }

    thresholds->limits[SENSOR_TEMP].min_valid     = DEFAULT_TEMP_MIN_C;
    thresholds->limits[SENSOR_TEMP].max_valid     = DEFAULT_TEMP_MAX_C;
    thresholds->limits[SENSOR_HUMIDITY].min_valid = DEFAULT_HUMIDITY_MIN_PCT;
    thresholds->limits[SENSOR_HUMIDITY].max_valid = DEFAULT_HUMIDITY_MAX_PCT;
    thresholds->limits[SENSOR_GAS].min_valid      = DEFAULT_GAS_MIN_PPM;
    thresholds->limits[SENSOR_GAS].max_valid      = DEFAULT_GAS_MAX_PPM;
    thresholds->limits[SENSOR_PRESSURE].min_valid = DEFAULT_PRESSURE_MIN_HPA;
    thresholds->limits[SENSOR_PRESSURE].max_valid = DEFAULT_PRESSURE_MAX_HPA;
}

const char *sensor_type_name(sensor_type_t type)
{
    switch (type) {
    case SENSOR_TEMP:     return "Temperature";
    case SENSOR_HUMIDITY: return "Humidity";
    case SENSOR_GAS:      return "Gas";
    case SENSOR_PRESSURE: return "Pressure";
    default:              return "Unknown";
    }
}

const char *sensor_type_unit(sensor_type_t type)
{
    switch (type) {
    case SENSOR_TEMP:     return "C";
    case SENSOR_HUMIDITY: return "%";
    case SENSOR_GAS:      return "ppm";
    case SENSOR_PRESSURE: return "hPa";
    default:              return "";
    }
}

void protocol_init_header(msg_header_t *hdr, uint16_t type, uint32_t request_id)
{
    if (hdr == NULL) {
        return;
    }
    memset(hdr, 0, sizeof(*hdr));
    hdr->type       = type;
    hdr->subtype    = 0U;
    hdr->magic      = MSG_PROTOCOL_MAGIC;
    hdr->version    = MSG_PROTOCOL_VERSION;
    hdr->request_id = request_id;
}
