#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "event_handler.h"
#include "protocol.h"
#include "error_codes.h"

int event_handler_verify_client_event(rcvid_t rcvid, const struct sigevent *event)
{
    if (rcvid <= 0 || event == NULL) {
        return ERR_INVALID_ARG;
    }

    if (MsgVerifyEvent(rcvid, event) == -1) {
        fprintf(stderr, "[server] MsgVerifyEvent failed for rcvid=%lld: %s\n",
                (long long)rcvid, strerror(errno));
        return ERR_EVENT_VERIFY_FAIL;
    }

    return ERR_OK;
}

int event_handler_notify_completion(rcvid_t rcvid,
                                    struct sigevent *event,
                                    uint32_t request_id,
                                    int32_t job_status)
{
    if (rcvid <= 0 || event == NULL || request_id == 0U) {
        return ERR_INVALID_ARG;
    }

    /* Update only allowed fields on the registered event handle */
    event->sigev_code            = (job_status == ERR_OK) ? PULSE_CODE_JOB_COMPLETE : PULSE_CODE_JOB_FAILED;
    event->sigev_value.sival_int = (int)request_id;

    if (MsgDeliverEvent(rcvid, event) == -1) {
        fprintf(stderr,
                "[server] MsgDeliverEvent failed for req=%u rcvid=%lld (errno=%d: %s)\n",
                request_id, (long long)rcvid, errno, strerror(errno));
        return ERR_EVENT_DELIVER_FAIL;
    }

    return ERR_OK;
}
