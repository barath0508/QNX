#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "notification_client.h"
#include "protocol.h"
#include "common.h"
#include "error_codes.h"

int notification_client_init(notification_client_t *nc)
{
    if (nc == NULL) {
        return ERR_INVALID_ARG;
    }

    memset(nc, 0, sizeof(*nc));
    nc->chid = -1;
    nc->coid = -1;

    nc->chid = ChannelCreate(_NTO_CHF_PRIVATE);
    if (nc->chid == -1) {
        perror("[client] ChannelCreate(_NTO_CHF_PRIVATE)");
        return ERR_CONNECT_FAILED;
    }

    nc->coid = ConnectAttach(0, 0, nc->chid, _NTO_SIDE_CHANNEL, 0);
    if (nc->coid == -1) {
        perror("[client] ConnectAttach");
        (void)ChannelDestroy(nc->chid);
        nc->chid = -1;
        return ERR_CONNECT_FAILED;
    }

    return ERR_OK;
}

int notification_client_prepare_event(notification_client_t *nc,
                                      int server_coid,
                                      uint32_t request_id,
                                      struct sigevent *out_event)
{
    struct sigevent ev;

    if (nc == NULL || out_event == NULL || nc->coid == -1 ||
        server_coid == -1 || request_id == 0U) {
        return ERR_INVALID_ARG;
    }

    notification_client_release_event(nc);

    memset(&ev, 0, sizeof(ev));
    SIGEV_PULSE_INT_INIT(&ev,
                         nc->coid,
                         SIGEV_PULSE_PRIO_INHERIT,
                         PULSE_CODE_JOB_COMPLETE,
                         (int)request_id);
    SIGEV_MAKE_UPDATEABLE(&ev);
    ev.sigev_notify |= SIGEV_FLAG_CODE_UPDATEABLE;

    if (MsgRegisterEvent(&ev, server_coid) == -1) {
        perror("[client] MsgRegisterEvent");
        return ERR_EVENT_REGISTER_FAIL;
    }

    nc->registered_event     = ev;
    nc->has_registered_event = true;
    *out_event               = ev;
    return ERR_OK;
}

int notification_client_wait(notification_client_t *nc,
                             uint32_t expected_request_id,
                             uint32_t timeout_sec,
                             int32_t *out_job_status)
{
    uint64_t deadline_ns;

    if (nc == NULL || nc->chid == -1 || expected_request_id == 0U) {
        return ERR_INVALID_ARG;
    }

    deadline_ns = common_monotonic_ns() + ((uint64_t)timeout_sec * NS_PER_SEC);

    while (1) {
        struct _pulse pulse;
        uint64_t now_ns;
        int rc;

        if (timeout_sec > 0U) {
            uint64_t rem_ns;
            now_ns = common_monotonic_ns();
            if (now_ns >= deadline_ns) {
                return ERR_NOTIFY_TIMEOUT;
            }
            rem_ns = deadline_ns - now_ns;
            if (TimerTimeout(CLOCK_MONOTONIC,
                             _NTO_TIMEOUT_RECEIVE,
                             NULL,
                             &rem_ns,
                             NULL) == -1) {
                perror("[client] TimerTimeout(MsgReceivePulse)");
                return ERR_NOTIFY_TIMEOUT;
            }
        }

        memset(&pulse, 0, sizeof(pulse));
        rc = MsgReceivePulse(nc->chid, &pulse, sizeof(pulse), NULL);
        if (rc == -1) {
            if (errno == EINTR) {
                continue;
            }
            if (errno == ETIMEDOUT) {
                return ERR_NOTIFY_TIMEOUT;
            }
            perror("[client] MsgReceivePulse");
            return ERR_IPC_RECV_FAILED;
        }

        if (pulse.code != PULSE_CODE_JOB_COMPLETE && pulse.code != PULSE_CODE_JOB_FAILED) {
            fprintf(stderr, "[client] Ignoring unexpected pulse code=%d\n", pulse.code);
            continue;
        }

        if ((uint32_t)pulse.value.sival_int != expected_request_id) {
            fprintf(stderr,
                    "[client] Discarding stale notification pulse (got req=%d, expected=%u)\n",
                    pulse.value.sival_int, expected_request_id);
            continue;
        }

        if (out_job_status != NULL) {
            *out_job_status = (pulse.code == PULSE_CODE_JOB_COMPLETE) ? ERR_OK : ERR_WORKER_FAILED;
        }
        return ERR_OK;
    }
}

void notification_client_release_event(notification_client_t *nc)
{
    if (nc == NULL || !nc->has_registered_event) {
        return;
    }

    if (MsgUnregisterEvent(&nc->registered_event) == -1) {
        if (errno != ESRCH) {
            perror("[client] MsgUnregisterEvent");
        }
    }
    memset(&nc->registered_event, 0, sizeof(nc->registered_event));
    nc->has_registered_event = false;
}

void notification_client_destroy(notification_client_t *nc)
{
    if (nc == NULL) {
        return;
    }

    notification_client_release_event(nc);

    if (nc->coid != -1) {
        if (ConnectDetach(nc->coid) == -1) {
            perror("[client] ConnectDetach(notif)");
        }
        nc->coid = -1;
    }

    if (nc->chid != -1) {
        if (ChannelDestroy(nc->chid) == -1) {
            perror("[client] ChannelDestroy(notif)");
        }
        nc->chid = -1;
    }
}
