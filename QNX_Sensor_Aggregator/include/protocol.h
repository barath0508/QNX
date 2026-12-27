#ifndef SENSOR_AGG_PROTOCOL_H
#define SENSOR_AGG_PROTOCOL_H

#include <stdint.h>
#include <sys/neutrino.h>
#include <sys/iomsg.h>
#include "sensor_data.h"

/**
 * @file protocol.h
 * @brief Common QNX IPC message definitions, pulse codes, and validation prototypes
 *        shared between sensor_client and sensor_server (REQ-5).
 */

#define MSG_PROTOCOL_MAGIC       0x514E5853U /* 'QNXS' */
#define MSG_PROTOCOL_VERSION     1U

/* User message types strictly above QNX reserved _IO_MAX (0x1FF) */
#define MSG_TYPE_SUBMIT_DATA     ((uint16_t)(_IO_MAX + 10U))
#define MSG_TYPE_GET_RESULT      ((uint16_t)(_IO_MAX + 11U))
#define MSG_TYPE_PING            ((uint16_t)(_IO_MAX + 12U))
#define MSG_TYPE_SHUTDOWN        ((uint16_t)(_IO_MAX + 13U))

/* QNX pulse codes within [_PULSE_CODE_MINAVAIL, _PULSE_CODE_MAXAVAIL] */
#define PULSE_CODE_JOB_COMPLETE  ((int8_t)(_PULSE_CODE_MINAVAIL + 10))
#define PULSE_CODE_JOB_FAILED    ((int8_t)(_PULSE_CODE_MINAVAIL + 11))

/**
 * @brief Common message header starting with uint16_t type as recommended by QNX docs.
 */
typedef struct {
    uint16_t type;
    uint16_t subtype;
    uint32_t magic;
    uint32_t version;
    uint32_t request_id;
} msg_header_t;

/**
 * @brief Header sent as send_iov[0] for MSG_TYPE_SUBMIT_DATA.
 *        send_iov[1] carries payload_bytes of sensor_sample_t[sample_count].
 */
typedef struct {
    msg_header_t        hdr;
    uint32_t            sample_count;
    uint32_t            payload_bytes;
    uint32_t            moving_avg_window;
    uint32_t            payload_crc32;
    sensor_thresholds_t thresholds;
    struct sigevent     notify_event; /* Registered via MsgRegisterEvent() */
} msg_submit_req_t;

/**
 * @brief Immediate acknowledgment returned via MsgReplyv() upon valid submission.
 *        Actual processing runs asynchronously in the 4-worker thread pool.
 */
typedef struct {
    msg_header_t hdr;
    int32_t      status;
    uint32_t     accepted_bytes;
    uint32_t     worker_count;
    uint32_t     reserved;
} msg_submit_ack_t;

/**
 * @brief Request sent after client receives the asynchronous completion pulse.
 */
typedef struct {
    msg_header_t hdr;
} msg_result_req_t;

/**
 * @brief Primary result header returned in riov[0] for MSG_TYPE_GET_RESULT.
 *        riov[1] receives worker_metrics_t[THREAD_POOL_WORKERS].
 *        riov[2] receives anomaly_record_t[MAX_REPORTED_ANOMALIES].
 */
typedef struct {
    msg_header_t     hdr;
    int32_t          status;
    uint32_t         reserved;
    sensor_summary_t summary;
} msg_result_resp_t;

/**
 * @brief Generic ping/control reply message.
 */
typedef struct {
    msg_header_t hdr;
    int32_t      status;
    uint32_t     active_jobs;
    uint32_t     completed_jobs;
    uint32_t     worker_count;
} msg_status_resp_t;

/**
 * @brief Server receive buffer large enough for a QNX _pulse or any control header.
 */
typedef union {
    uint16_t         type;
    struct _pulse    pulse;
    msg_header_t     hdr;
    msg_submit_req_t submit_req;
    msg_result_req_t result_req;
} server_rx_buf_t;

/* Protocol helper APIs implemented in common/protocol.c */
void protocol_init_header(msg_header_t *hdr, uint16_t type, uint32_t request_id);

/* Validation APIs implemented in common/validation.c */
int validate_message_header(const msg_header_t *hdr);
int validate_thresholds(const sensor_thresholds_t *thresholds);
int validate_submit_request(const msg_submit_req_t *req, size_t total_msg_len);
int validate_sensor_sample(const sensor_sample_t *sample);

#endif /* SENSOR_AGG_PROTOCOL_H */
