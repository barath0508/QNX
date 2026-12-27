#ifndef SENSOR_AGG_NOTIFICATION_CLIENT_H
#define SENSOR_AGG_NOTIFICATION_CLIENT_H

#include <stdint.h>
#include <stdbool.h>
#include <sys/neutrino.h>

/**
 * @file notification_client.h
 * @brief Client-side QNX asynchronous pulse notification endpoint using
 *        ChannelCreate(), ConnectAttach(), MsgRegisterEvent(), and MsgReceivePulse().
 */

typedef struct {
    int             chid;
    int             coid;
    bool            has_registered_event;
    struct sigevent registered_event;
} notification_client_t;

/**
 * @brief Create private notification channel and self-connection for pulse delivery.
 */
int notification_client_init(notification_client_t *nc);

/**
 * @brief Initialize a SIGEV_PULSE event and register it securely via MsgRegisterEvent().
 */
int notification_client_prepare_event(notification_client_t *nc,
                                      int server_coid,
                                      uint32_t request_id,
                                      struct sigevent *out_event);

/**
 * @brief Wait for the matching completion pulse with bounded timeout.
 *        Discards stale pulses from earlier requests.
 */
int notification_client_wait(notification_client_t *nc,
                             uint32_t expected_request_id,
                             uint32_t timeout_sec,
                             int32_t *out_job_status);

/**
 * @brief Unregister any active secure event handle via MsgUnregisterEvent().
 */
void notification_client_release_event(notification_client_t *nc);

/**
 * @brief Unregister active event (if any), detach connection, and destroy channel.
 */
void notification_client_destroy(notification_client_t *nc);

#endif /* SENSOR_AGG_NOTIFICATION_CLIENT_H */
