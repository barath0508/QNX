#ifndef SENSOR_AGG_ERROR_CODES_H
#define SENSOR_AGG_ERROR_CODES_H

/**
 * @file error_codes.h
 * @brief Standardized status and error codes across client, server, and common modules.
 */

typedef enum {
    ERR_OK                   = 0,
    ERR_INVALID_ARG          = -1,
    ERR_OUT_OF_MEMORY        = -2,
    ERR_INVALID_MSG_MAGIC    = -3,
    ERR_INVALID_MSG_VERSION  = -4,
    ERR_INVALID_MSG_TYPE     = -5,
    ERR_INVALID_PAYLOAD_SIZE = -6,
    ERR_INVALID_SAMPLE_COUNT = -7,
    ERR_INVALID_THRESHOLD    = -8,
    ERR_INVALID_WINDOW       = -9,
    ERR_CHECKSUM_MISMATCH    = -10,
    ERR_CONNECT_FAILED       = -11,
    ERR_CONNECT_TIMEOUT      = -12,
    ERR_IPC_SEND_FAILED      = -13,
    ERR_IPC_RECV_FAILED      = -14,
    ERR_IPC_REPLY_FAILED     = -15,
    ERR_IPC_READ_FAILED      = -16,
    ERR_EVENT_REGISTER_FAIL  = -17,
    ERR_EVENT_VERIFY_FAIL    = -18,
    ERR_EVENT_DELIVER_FAIL   = -19,
    ERR_NOTIFY_TIMEOUT       = -20,
    ERR_STALE_NOTIFICATION   = -21,
    ERR_THREAD_POOL_FAIL     = -22,
    ERR_WORKER_FAILED        = -23,
    ERR_QUEUE_FULL           = -24,
    ERR_JOB_NOT_FOUND        = -25,
    ERR_JOB_NOT_READY        = -26,
    ERR_ACCESS_DENIED        = -27,
    ERR_SHUTDOWN             = -28
} agg_error_t;

/**
 * @brief Return a human-readable string describing an agg_error_t value.
 */
const char *agg_error_to_str(agg_error_t err);

#endif /* SENSOR_AGG_ERROR_CODES_H */
