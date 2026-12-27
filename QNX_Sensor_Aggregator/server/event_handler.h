#ifndef SENSOR_AGG_EVENT_HANDLER_H
#define SENSOR_AGG_EVENT_HANDLER_H

#include <stdint.h>
#include <sys/neutrino.h>

/**
 * @file event_handler.h
 * @brief Server-side QNX secure event verification and asynchronous pulse delivery.
 */

/**
 * @brief Verify that the client's submitted sigevent handle is valid for rcvid.
 */
int event_handler_verify_client_event(rcvid_t rcvid, const struct sigevent *event);

/**
 * @brief Deliver completion or failure notification asynchronously using MsgDeliverEvent().
 */
int event_handler_notify_completion(rcvid_t rcvid,
                                    struct sigevent *event,
                                    uint32_t request_id,
                                    int32_t job_status);

#endif /* SENSOR_AGG_EVENT_HANDLER_H */
