#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "server_ipc.h"
#include "event_handler.h"
#include "common.h"
#include "error_codes.h"

static void free_job_buffers(sensor_job_t *job)
{
    if (job == NULL) {
        return;
    }
    free(job->samples);
    job->samples = NULL;
    free(job->filtered_values);
    job->filtered_values = NULL;
}

static void reset_job_slot(sensor_job_t *job)
{
    uint32_t slot_idx;
    pthread_mutex_t saved_mutex;

    if (job == NULL) {
        return;
    }

    free_job_buffers(job);
    slot_idx = job->slot_index;
    saved_mutex = job->job_mutex;
    memset(job, 0, sizeof(*job));
    job->slot_index = slot_idx;
    job->job_mutex = saved_mutex;
    job->state = JOB_STATE_FREE;
}

static sensor_job_t *acquire_free_job_slot(server_ipc_ctx_t *ctx)
{
    uint32_t i;
    for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
        if (ctx->jobs[i].state == JOB_STATE_FREE) {
            return &ctx->jobs[i];
        }
    }
    return NULL;
}

static bool has_duplicate_active_request(const server_ipc_ctx_t *ctx,
                                         int32_t scoid,
                                         uint32_t request_id)
{
    uint32_t i;
    for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
        if (ctx->jobs[i].state != JOB_STATE_FREE &&
            ctx->jobs[i].client_scoid == scoid &&
            ctx->jobs[i].request_id == request_id) {
            return true;
        }
    }
    return false;
}

static void handle_client_disconnect(server_ipc_ctx_t *ctx, int32_t scoid)
{
    uint32_t i;
    uint32_t in_flight = 0U;

    pthread_mutex_lock(&ctx->store_mutex);
    for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
        sensor_job_t *job = &ctx->jobs[i];
        if (job->state != JOB_STATE_FREE && job->client_scoid == scoid) {
            if (job->state == JOB_STATE_PROCESSING) {
                job->client_disconnected = true;
                in_flight++;
            } else {
                reset_job_slot(job);
            }
        }
    }
    pthread_mutex_unlock(&ctx->store_mutex);

    if (in_flight == 0U) {
        if (ConnectDetach(scoid) == -1) {
            if (errno != EINVAL && errno != EBADF) {
                perror("[server] ConnectDetach");
            }
        }
    } else if (ctx->verbose) {
        printf("[server] Client scoid=%d disconnected with %u in-flight job(s); deferring detach\n",
               scoid, in_flight);
    }
}

static void handle_submit_data(server_ipc_ctx_t *ctx,
                               rcvid_t rcvid,
                               const struct _msg_info *info,
                               const msg_submit_req_t *req)
{
    int rc;
    sensor_job_t *job = NULL;
    sensor_sample_t *samples = NULL;
    double *filtered = NULL;
    iov_t read_iov[THREAD_POOL_WORKERS];
    iov_t ack_iov[1];
    msg_submit_ack_t ack;
    uint32_t base_count;
    uint32_t remainder;
    uint32_t offset_idx = 0U;
    uint32_t w;
    ssize_t bytes_read;
    uint32_t actual_crc;

    rc = validate_submit_request(req, (size_t)info->srcmsglen);
    if (rc != ERR_OK) {
        int err_no = (rc == ERR_INVALID_PAYLOAD_SIZE || rc == ERR_INVALID_SAMPLE_COUNT)
                     ? EMSGSIZE
                     : EINVAL;
        fprintf(stderr, "[server] Rejected SUBMIT_DATA from pid=%d: %s (%d)\n",
                (int)info->pid, agg_error_to_str((agg_error_t)rc), rc);
        if (MsgError(rcvid, err_no) == -1) {
            perror("[server] MsgError(submit validation)");
        }
        return;
    }

    if (event_handler_verify_client_event(rcvid, &req->notify_event) != ERR_OK) {
        fprintf(stderr, "[server] MsgVerifyEvent failed for pid=%d req=%u\n",
                (int)info->pid, req->hdr.request_id);
        if (MsgError(rcvid, EINVAL) == -1) {
            perror("[server] MsgError(event verify)");
        }
        return;
    }

    samples = (sensor_sample_t *)calloc(req->sample_count, sizeof(sensor_sample_t));
    filtered = (double *)calloc(req->sample_count, sizeof(double));
    if (samples == NULL || filtered == NULL) {
        free(samples);
        free(filtered);
        if (MsgError(rcvid, ENOMEM) == -1) {
            perror("[server] MsgError(ENOMEM)");
        }
        return;
    }

    /* Partition payload read directly into 4 worker-aligned IOV segments */
    base_count = req->sample_count / THREAD_POOL_WORKERS;
    remainder  = req->sample_count % THREAD_POOL_WORKERS;
    for (w = 0U; w < THREAD_POOL_WORKERS; ++w) {
        uint32_t count_w = base_count + ((w < remainder) ? 1U : 0U);
        SETIOV(&read_iov[w], &samples[offset_idx], (size_t)count_w * sizeof(sensor_sample_t));
        offset_idx += count_w;
    }

    bytes_read = MsgReadv(rcvid, read_iov, THREAD_POOL_WORKERS, sizeof(msg_submit_req_t));
    if (bytes_read == -1 || (uint32_t)bytes_read != req->payload_bytes) {
        fprintf(stderr, "[server] MsgReadv failed: read=%zd expected=%u errno=%d (%s)\n",
                bytes_read, req->payload_bytes, errno, strerror(errno));
        free(samples);
        free(filtered);
        if (MsgError(rcvid, EBADMSG) == -1) {
            perror("[server] MsgError(MsgReadv)");
        }
        return;
    }

    actual_crc = common_crc32(samples, req->payload_bytes);
    if (actual_crc != req->payload_crc32) {
        fprintf(stderr, "[server] CRC32 mismatch for req=%u: got=0x%08X expected=0x%08X\n",
                req->hdr.request_id, actual_crc, req->payload_crc32);
        free(samples);
        free(filtered);
        if (MsgError(rcvid, EBADMSG) == -1) {
            perror("[server] MsgError(CRC)");
        }
        return;
    }

    pthread_mutex_lock(&ctx->store_mutex);
    if (has_duplicate_active_request(ctx, info->scoid, req->hdr.request_id)) {
        pthread_mutex_unlock(&ctx->store_mutex);
        free(samples);
        free(filtered);
        if (MsgError(rcvid, EEXIST) == -1) {
            perror("[server] MsgError(duplicate req)");
        }
        return;
    }

    job = acquire_free_job_slot(ctx);
    if (job == NULL) {
        pthread_mutex_unlock(&ctx->store_mutex);
        free(samples);
        free(filtered);
        if (MsgError(rcvid, EAGAIN) == -1) {
            perror("[server] MsgError(queue full)");
        }
        return;
    }

    reset_job_slot(job);
    job->state               = JOB_STATE_PROCESSING;
    job->request_id          = req->hdr.request_id;
    job->rcvid               = rcvid;
    job->client_scoid        = info->scoid;
    job->client_pid          = info->pid;
    job->client_disconnected = false;
    job->sample_count        = req->sample_count;
    job->payload_bytes       = req->payload_bytes;
    job->moving_avg_window   = req->moving_avg_window;
    job->thresholds          = req->thresholds;
    job->notify_event        = req->notify_event;
    job->samples             = samples;
    job->filtered_values     = filtered;
    job->submitted_ns        = common_monotonic_ns();
    pthread_mutex_unlock(&ctx->store_mutex);

    memset(&ack, 0, sizeof(ack));
    protocol_init_header(&ack.hdr, MSG_TYPE_SUBMIT_DATA, req->hdr.request_id);
    ack.status         = ERR_OK;
    ack.accepted_bytes = req->payload_bytes;
    ack.worker_count   = THREAD_POOL_WORKERS;

    SETIOV(&ack_iov[0], &ack, sizeof(ack));
    if (MsgReplyv(rcvid, EOK, ack_iov, 1) == -1) {
        perror("[server] MsgReplyv(ack)");
        pthread_mutex_lock(&ctx->store_mutex);
        reset_job_slot(job);
        pthread_mutex_unlock(&ctx->store_mutex);
        return;
    }

    ctx->handled_requests++;
    if (ctx->verbose) {
        printf("[server] Accepted req=%u pid=%d samples=%u bytes=%u; dispatching to %u workers\n",
               req->hdr.request_id, (int)info->pid, req->sample_count,
               req->payload_bytes, THREAD_POOL_WORKERS);
    }

    rc = agg_thread_pool_submit_job(&ctx->pool, job);
    if (rc != ERR_OK) {
        struct sigevent fail_ev;
        fprintf(stderr, "[server] Failed to submit job req=%u to thread pool (%s)\n",
                req->hdr.request_id, agg_error_to_str((agg_error_t)rc));
        pthread_mutex_lock(&ctx->store_mutex);
        job->state = JOB_STATE_FAILED;
        job->summary.request_id = req->hdr.request_id;
        job->summary.worker_count = THREAD_POOL_WORKERS;
        job->summary.job_status = rc;
        fail_ev = job->notify_event;
        pthread_mutex_unlock(&ctx->store_mutex);
        (void)event_handler_notify_completion(rcvid, &fail_ev, req->hdr.request_id, rc);
    }
}

static void handle_get_result(server_ipc_ctx_t *ctx,
                              rcvid_t rcvid,
                              const struct _msg_info *info,
                              const msg_result_req_t *req)
{
    uint32_t i;
    sensor_job_t *found = NULL;
    msg_result_resp_t resp;
    worker_metrics_t metrics[THREAD_POOL_WORKERS];
    anomaly_record_t anomalies[MAX_REPORTED_ANOMALIES];
    iov_t rep_iov[3];

    if (req->hdr.request_id == 0U || (size_t)info->srcmsglen < sizeof(msg_result_req_t)) {
        if (MsgError(rcvid, EINVAL) == -1) {
            perror("[server] MsgError(get_result invalid)");
        }
        return;
    }

    memset(&resp, 0, sizeof(resp));
    memset(metrics, 0, sizeof(metrics));
    memset(anomalies, 0, sizeof(anomalies));

    pthread_mutex_lock(&ctx->store_mutex);
    for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
        sensor_job_t *slot = &ctx->jobs[i];
        if (slot->state != JOB_STATE_FREE &&
            slot->client_scoid == info->scoid &&
            slot->request_id == req->hdr.request_id) {
            found = slot;
            break;
        }
    }

    if (found == NULL) {
        pthread_mutex_unlock(&ctx->store_mutex);
        if (MsgError(rcvid, ENOENT) == -1) {
            perror("[server] MsgError(job not found)");
        }
        return;
    }

    if (found->state == JOB_STATE_PROCESSING) {
        pthread_mutex_unlock(&ctx->store_mutex);
        if (MsgError(rcvid, EAGAIN) == -1) {
            perror("[server] MsgError(job not ready)");
        }
        return;
    }

    protocol_init_header(&resp.hdr, MSG_TYPE_GET_RESULT, req->hdr.request_id);
    resp.status  = found->summary.job_status;
    resp.summary = found->summary;
    memcpy(metrics, found->worker_metrics, sizeof(metrics));
    memcpy(anomalies, found->anomalies, sizeof(anomalies));

    reset_job_slot(found);
    pthread_mutex_unlock(&ctx->store_mutex);

    SETIOV(&rep_iov[0], &resp, sizeof(resp));
    SETIOV(&rep_iov[1], metrics, sizeof(metrics));
    SETIOV(&rep_iov[2], anomalies, sizeof(anomalies));

    if (MsgReplyv(rcvid, EOK, rep_iov, 3) == -1) {
        perror("[server] MsgReplyv(get_result)");
    } else if (ctx->verbose) {
        printf("[server] Delivered result for req=%u pid=%d (anomalies=%u)\n",
               req->hdr.request_id, (int)info->pid, resp.summary.total_anomalies);
    }
}

static void handle_ping(server_ipc_ctx_t *ctx, rcvid_t rcvid, const msg_header_t *hdr)
{
    uint32_t i;
    uint32_t active = 0U;
    msg_status_resp_t resp;
    iov_t rep_iov[1];

    memset(&resp, 0, sizeof(resp));
    protocol_init_header(&resp.hdr, MSG_TYPE_PING, hdr->request_id);
    resp.status       = ERR_OK;
    resp.worker_count = THREAD_POOL_WORKERS;

    pthread_mutex_lock(&ctx->store_mutex);
    for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
        if (ctx->jobs[i].state == JOB_STATE_PROCESSING) {
            active++;
        }
    }
    resp.active_jobs    = active;
    resp.completed_jobs = ctx->completed_jobs;
    pthread_mutex_unlock(&ctx->store_mutex);

    SETIOV(&rep_iov[0], &resp, sizeof(resp));
    if (MsgReplyv(rcvid, EOK, rep_iov, 1) == -1) {
        perror("[server] MsgReplyv(ping)");
    }
}

void server_ipc_on_job_complete(sensor_job_t *job, void *user_ctx)
{
    server_ipc_ctx_t *ctx = (server_ipc_ctx_t *)user_ctx;
    int32_t scoid_to_detach = -1;
    rcvid_t target_rcvid;
    struct sigevent target_event;
    uint32_t req_id;
    int32_t job_status;
    bool disconnected;
    uint64_t total_ns;
    uint32_t i;

    if (ctx == NULL || job == NULL) {
        return;
    }

    pthread_mutex_lock(&ctx->store_mutex);
    disconnected = job->client_disconnected;
    target_rcvid = job->rcvid;
    target_event = job->notify_event;
    req_id       = job->request_id;
    job_status   = job->summary.job_status;
    total_ns     = job->summary.total_processing_time_ns;

    if (disconnected) {
        int32_t scoid = job->client_scoid;
        bool more_in_flight = false;

        reset_job_slot(job);
        for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
            if (ctx->jobs[i].state == JOB_STATE_PROCESSING &&
                ctx->jobs[i].client_scoid == scoid) {
                more_in_flight = true;
                break;
            }
        }
        if (!more_in_flight) {
            scoid_to_detach = scoid;
        }
        ctx->completed_jobs++;
        pthread_mutex_unlock(&ctx->store_mutex);

        if (scoid_to_detach != -1) {
            if (ConnectDetach(scoid_to_detach) == -1 && errno != EINVAL && errno != EBADF) {
                perror("[server] ConnectDetach(deferred)");
            }
        }
        return;
    }

    job->state = (job_status == ERR_OK) ? JOB_STATE_READY : JOB_STATE_FAILED;
    ctx->completed_jobs++;
    pthread_mutex_unlock(&ctx->store_mutex);

    if (ctx->verbose) {
        printf("[server] Job req=%u completed (status=%s, time=%.3f ms); sending async pulse\n",
               req_id, agg_error_to_str((agg_error_t)job_status),
               (double)total_ns / (double)NS_PER_MS);
    }

    (void)event_handler_notify_completion(target_rcvid, &target_event, req_id, job_status);
}

int server_ipc_init(server_ipc_ctx_t *ctx,
                    const char *attach_name,
                    uint32_t max_requests,
                    bool verbose)
{
    uint32_t i;
    int rc;

    if (ctx == NULL || attach_name == NULL || attach_name[0] == '\0') {
        return ERR_INVALID_ARG;
    }

    memset(ctx, 0, sizeof(*ctx));
    snprintf(ctx->attach_name, sizeof(ctx->attach_name), "%s", attach_name);
    ctx->verbose      = verbose;
    ctx->max_requests = max_requests;

    rc = pthread_mutex_init(&ctx->store_mutex, NULL);
    if (rc != 0) {
        fprintf(stderr, "[server] pthread_mutex_init(store_mutex) failed: %s\n", strerror(rc));
        return ERR_THREAD_POOL_FAIL;
    }
    ctx->store_mutex_init = true;

    for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
        ctx->jobs[i].slot_index = i;
        ctx->jobs[i].state = JOB_STATE_FREE;
        rc = pthread_mutex_init(&ctx->jobs[i].job_mutex, NULL);
        if (rc != 0) {
            fprintf(stderr, "[server] pthread_mutex_init(job[%u]) failed: %s\n", i, strerror(rc));
            server_ipc_destroy(ctx);
            return ERR_THREAD_POOL_FAIL;
        }
        ctx->job_mutex_init[i] = true;
    }

    ctx->attach = name_attach(NULL, ctx->attach_name, 0);
    if (ctx->attach == NULL) {
        perror("[server] name_attach");
        server_ipc_destroy(ctx);
        return ERR_CONNECT_FAILED;
    }

    rc = agg_thread_pool_init(&ctx->pool, server_ipc_on_job_complete, ctx, verbose);
    if (rc != ERR_OK) {
        fprintf(stderr, "[server] agg_thread_pool_init failed: %s\n",
                agg_error_to_str((agg_error_t)rc));
        server_ipc_destroy(ctx);
        return rc;
    }
    ctx->pool_init = true;

    printf("[server] Registered QNX service '/dev/name/local/%s' (chid=%d, workers=%u)\n",
           ctx->attach_name, ctx->attach->chid, THREAD_POOL_WORKERS);
    fflush(stdout);
    return ERR_OK;
}

int server_ipc_run(server_ipc_ctx_t *ctx, volatile int *stop_flag)
{
    server_rx_buf_t rx_buf;
    struct _msg_info info;
    iov_t recv_iov[1];
    rcvid_t rcvid;

    if (ctx == NULL || ctx->attach == NULL || stop_flag == NULL) {
        return ERR_INVALID_ARG;
    }

    while (!(*stop_flag)) {
        if (ctx->max_requests > 0U) {
            uint32_t done_cnt;
            pthread_mutex_lock(&ctx->store_mutex);
            done_cnt = ctx->completed_jobs;
            pthread_mutex_unlock(&ctx->store_mutex);
            if (done_cnt >= ctx->max_requests) {
                /* Wait briefly only if a client still needs to pull its result */
                bool any_ready = false;
                uint32_t i;
                pthread_mutex_lock(&ctx->store_mutex);
                for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
                    if (ctx->jobs[i].state != JOB_STATE_FREE) {
                        any_ready = true;
                        break;
                    }
                }
                pthread_mutex_unlock(&ctx->store_mutex);
                if (!any_ready) {
                    break;
                }
            }
        }

        memset(&rx_buf, 0, sizeof(rx_buf));
        memset(&info, 0, sizeof(info));
        SETIOV(&recv_iov[0], &rx_buf, sizeof(rx_buf));

        rcvid = MsgReceivev(ctx->attach->chid, recv_iov, 1, &info);
        if (rcvid == -1) {
            if (errno == EINTR) {
                if (*stop_flag) {
                    break;
                }
                continue;
            }
            perror("[server] MsgReceivev");
            return ERR_IPC_RECV_FAILED;
        }

        if (rcvid == 0) {
            switch (rx_buf.pulse.code) {
            case _PULSE_CODE_DISCONNECT:
                handle_client_disconnect(ctx, rx_buf.pulse.scoid);
                break;
            case _PULSE_CODE_UNBLOCK:
                if (MsgError((rcvid_t)rx_buf.pulse.value.sival_long, ETIMEDOUT) == -1) {
                    if (errno != ESRCH) {
                        perror("[server] MsgError(unblock)");
                    }
                }
                break;
            default:
                if (ctx->verbose) {
                    printf("[server] Received kernel/user pulse code=%d\n", rx_buf.pulse.code);
                }
                break;
            }
            continue;
        }

        /* Reject QNX system / I/O messages not handled by name_attach channel */
        if (rx_buf.type <= _IO_MAX) {
            if (MsgError(rcvid, ENOSYS) == -1) {
                perror("[server] MsgError(ENOSYS)");
            }
            continue;
        }

        if (info.msglen < (ssize_t)sizeof(msg_header_t)) {
            fprintf(stderr, "[server] Truncated message header (%zd bytes) from pid=%d\n",
                    info.msglen, (int)info.pid);
            if (MsgError(rcvid, EBADMSG) == -1) {
                perror("[server] MsgError(short header)");
            }
            continue;
        }

        if (validate_message_header(&rx_buf.hdr) != ERR_OK) {
            fprintf(stderr, "[server] Rejected invalid message (type=0x%04X magic=0x%08X ver=%u) from pid=%d\n",
                    rx_buf.hdr.type, rx_buf.hdr.magic, rx_buf.hdr.version, (int)info.pid);
            if (MsgError(rcvid, EBADMSG) == -1) {
                perror("[server] MsgError(invalid header)");
            }
            continue;
        }

        switch (rx_buf.hdr.type) {
        case MSG_TYPE_SUBMIT_DATA:
            if (info.msglen < (ssize_t)sizeof(msg_submit_req_t)) {
                if (MsgError(rcvid, EBADMSG) == -1) {
                    perror("[server] MsgError(short submit_req)");
                }
                break;
            }
            handle_submit_data(ctx, rcvid, &info, &rx_buf.submit_req);
            break;

        case MSG_TYPE_GET_RESULT:
            handle_get_result(ctx, rcvid, &info, &rx_buf.result_req);
            break;

        case MSG_TYPE_PING:
            handle_ping(ctx, rcvid, &rx_buf.hdr);
            break;

        case MSG_TYPE_SHUTDOWN: {
            msg_status_resp_t resp;
            iov_t rep_iov[1];

            memset(&resp, 0, sizeof(resp));
            protocol_init_header(&resp.hdr, MSG_TYPE_SHUTDOWN, rx_buf.hdr.request_id);
            resp.status       = ERR_OK;
            resp.worker_count = THREAD_POOL_WORKERS;
            SETIOV(&rep_iov[0], &resp, sizeof(resp));
            if (MsgReplyv(rcvid, EOK, rep_iov, 1) == -1) {
                perror("[server] MsgReplyv(shutdown)");
            }
            *stop_flag = 1;
            break;
        }

        default:
            if (MsgError(rcvid, EBADMSG) == -1) {
                perror("[server] MsgError(unknown type)");
            }
            break;
        }
    }

    return ERR_OK;
}

void server_ipc_destroy(server_ipc_ctx_t *ctx)
{
    uint32_t i;

    if (ctx == NULL) {
        return;
    }

    if (ctx->pool_init) {
        agg_thread_pool_destroy(&ctx->pool);
        ctx->pool_init = false;
    }

    if (ctx->store_mutex_init) {
        pthread_mutex_lock(&ctx->store_mutex);
        for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
            free_job_buffers(&ctx->jobs[i]);
            ctx->jobs[i].state = JOB_STATE_FREE;
        }
        pthread_mutex_unlock(&ctx->store_mutex);
    }

    for (i = 0U; i < MAX_CONCURRENT_JOBS; ++i) {
        if (ctx->job_mutex_init[i]) {
            pthread_mutex_destroy(&ctx->jobs[i].job_mutex);
            ctx->job_mutex_init[i] = false;
        }
    }

    if (ctx->store_mutex_init) {
        pthread_mutex_destroy(&ctx->store_mutex);
        ctx->store_mutex_init = false;
    }

    if (ctx->attach != NULL) {
        if (name_detach(ctx->attach, 0) == -1) {
            perror("[server] name_detach");
        }
        ctx->attach = NULL;
    }
}
