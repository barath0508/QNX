#include <math.h>
#include <stddef.h>
#include "protocol.h"
#include "error_codes.h"

int validate_message_header(const msg_header_t *hdr)
{
    if (hdr == NULL) {
        return ERR_INVALID_ARG;
    }

    if (hdr->magic != MSG_PROTOCOL_MAGIC) {
        return ERR_INVALID_MSG_MAGIC;
    }

    if (hdr->version != MSG_PROTOCOL_VERSION) {
        return ERR_INVALID_MSG_VERSION;
    }

    switch (hdr->type) {
    case MSG_TYPE_SUBMIT_DATA:
    case MSG_TYPE_GET_RESULT:
    case MSG_TYPE_PING:
    case MSG_TYPE_SHUTDOWN:
        return ERR_OK;
    default:
        return ERR_INVALID_MSG_TYPE;
    }
}

int validate_thresholds(const sensor_thresholds_t *thresholds)
{
    size_t i;

    if (thresholds == NULL) {
        return ERR_INVALID_ARG;
    }

    for (i = 0U; i < SENSOR_TYPE_COUNT; ++i) {
        double lo = thresholds->limits[i].min_valid;
        double hi = thresholds->limits[i].max_valid;

        if (!isfinite(lo) || !isfinite(hi) || lo >= hi) {
            return ERR_INVALID_THRESHOLD;
        }
    }

    return ERR_OK;
}

int validate_submit_request(const msg_submit_req_t *req, size_t total_msg_len)
{
    int rc;
    uint64_t expected_payload;
    uint64_t expected_total;

    if (req == NULL) {
        return ERR_INVALID_ARG;
    }

    rc = validate_message_header(&req->hdr);
    if (rc != ERR_OK) {
        return rc;
    }

    if (req->hdr.type != MSG_TYPE_SUBMIT_DATA) {
        return ERR_INVALID_MSG_TYPE;
    }

    if (req->hdr.request_id == 0U) {
        return ERR_INVALID_ARG;
    }

    if (req->sample_count < MIN_SAMPLE_COUNT) {
        return ERR_INVALID_SAMPLE_COUNT;
    }

    if (req->payload_bytes < MIN_PAYLOAD_BYTES || req->payload_bytes > MAX_PAYLOAD_BYTES) {
        return ERR_INVALID_PAYLOAD_SIZE;
    }

    expected_payload = (uint64_t)req->sample_count * (uint64_t)sizeof(sensor_sample_t);
    if (expected_payload != (uint64_t)req->payload_bytes) {
        return ERR_INVALID_PAYLOAD_SIZE;
    }

    expected_total = (uint64_t)sizeof(msg_submit_req_t) + expected_payload;
    if ((uint64_t)total_msg_len != expected_total) {
        return ERR_INVALID_PAYLOAD_SIZE;
    }

    if (req->moving_avg_window < MIN_MOVING_AVG_WINDOW ||
        req->moving_avg_window > MAX_MOVING_AVG_WINDOW) {
        return ERR_INVALID_WINDOW;
    }

    rc = validate_thresholds(&req->thresholds);
    if (rc != ERR_OK) {
        return rc;
    }

    return ERR_OK;
}

int validate_sensor_sample(const sensor_sample_t *sample)
{
    if (sample == NULL) {
        return ERR_INVALID_ARG;
    }

    if (sample->sensor_type >= SENSOR_TYPE_COUNT) {
        return ERR_INVALID_ARG;
    }

    if (!isfinite(sample->value)) {
        return ERR_INVALID_ARG;
    }

    return ERR_OK;
}
