#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <sys/uio.h>

#include "config.h"
#include "common.h"
#include "error_codes.h"
#include "protocol.h"
#include "sensor_generator.h"
#include "notification_client.h"

typedef struct {
    const char *server_name;
    uint32_t    sample_count;
    uint32_t    seed;
    uint32_t    window_size;
    uint32_t    repeat_count;
    uint32_t    timeout_sec;
    uint32_t    anomaly_percent;
    bool        test_invalid_msg;
    bool        test_small_payload;
    bool        shutdown_server;
    bool        verbose;
} client_opts_t;

static void print_usage(const char *prog)
{
    printf("Usage: %s [options]\n"
           "Options:\n"
           "  -S <name>              Server attach name (default: %s)\n"
           "  -n <samples>           Sample count >= %u (default: %u -> 65536 bytes)\n"
           "  -s <seed>              PRNG seed, 0 = clock entropy (default: %u)\n"
           "  -w <window>            Moving average window %u..%u (default: %u)\n"
           "  -r <repeat>            Number of sequential requests (default: 1)\n"
           "  -t <seconds>           Connection/notification timeout (default: %u)\n"
           "  -a <percent>           Injected anomaly rate 0..100%% (default: 2)\n"
           "  -N                     Normal-only mode (sets anomaly rate to 0%%)\n"
           "  --test-invalid-msg     Send invalid message type and verify rejection\n"
           "  --test-small-payload   Send < 64 KB payload and verify rejection\n"
           "  --shutdown-server      Request clean remote server shutdown\n"
           "  -v                     Verbose output\n"
           "  -h                     Show this help\n",
           prog, DEFAULT_SERVER_NAME, MIN_SAMPLE_COUNT, DEFAULT_SAMPLE_COUNT,
           DEFAULT_RANDOM_SEED, MIN_MOVING_AVG_WINDOW, MAX_MOVING_AVG_WINDOW,
           DEFAULT_MOVING_AVG_WINDOW, DEFAULT_CONNECT_TIMEOUT_SEC);
}

static int client_connect_with_timeout(const char *server_name,
                                       uint32_t timeout_sec,
                                       int *out_coid,
                                       bool verbose)
{
    uint64_t start_ns;
    uint64_t deadline_ns;
    uint32_t attempt = 0U;

    if (server_name == NULL || out_coid == NULL) {
        return ERR_INVALID_ARG;
    }

    *out_coid = -1;
    start_ns = common_monotonic_ns();
    deadline_ns = start_ns + ((uint64_t)timeout_sec * NS_PER_SEC);

    while (1) {
        int coid = name_open(server_name, 0);
        if (coid != -1) {
            if (verbose) {
                double elapsed_ms = (double)(common_monotonic_ns() - start_ns) / (double)NS_PER_MS;
                printf("[client] Connected to '%s' (coid=%d) in %.2f ms\n",
                       server_name, coid, elapsed_ms);
            }
            *out_coid = coid;
            return ERR_OK;
        }

        int saved_errno = errno;
        if (saved_errno != ENOENT && saved_errno != EINTR) {
            fprintf(stderr, "[client] name_open('%s') failed immediately: %s\n",
                    server_name, strerror(saved_errno));
            return ERR_CONNECT_FAILED;
        }

        uint64_t now_ns = common_monotonic_ns();
        if (timeout_sec == 0U || now_ns >= deadline_ns) {
            double elapsed_s = (double)(now_ns - start_ns) / (double)NS_PER_SEC;
            fprintf(stderr, "[client] Connection to '%s' timed out after %.2f s (%s)\n",
                    server_name, elapsed_s, strerror(saved_errno));
            return (timeout_sec == 0U) ? ERR_CONNECT_FAILED : ERR_CONNECT_TIMEOUT;
        }

        if (attempt == 0U) {
            printf("[client] Server '%s' unavailable; retrying for up to %u s...\n",
                   server_name, timeout_sec);
            fflush(stdout);
        }
        attempt++;

        uint64_t remaining_ms = (deadline_ns - now_ns) / NS_PER_MS;
        uint32_t sleep_ms = (remaining_ms < CONNECT_RETRY_INTERVAL_MS)
                            ? (uint32_t)remaining_ms
                            : CONNECT_RETRY_INTERVAL_MS;
        if (sleep_ms == 0U) {
            sleep_ms = 1U;
        }
        common_sleep_ms(sleep_ms);
    }
}

static int client_send_with_timeout(int coid,
                                    const iov_t *siov,
                                    size_t sparts,
                                    const iov_t *riov,
                                    size_t rparts,
                                    uint32_t timeout_sec,
                                    long *out_reply_status)
{
    uint64_t timeout_ns = (uint64_t)timeout_sec * NS_PER_SEC;
    long status;

    if (timeout_sec > 0U) {
        if (TimerTimeout(CLOCK_MONOTONIC,
                         _NTO_TIMEOUT_SEND | _NTO_TIMEOUT_REPLY,
                         NULL,
                         &timeout_ns,
                         NULL) == -1) {
            perror("[client] TimerTimeout");
            return ERR_IPC_SEND_FAILED;
        }
    }

    status = MsgSendv(coid, siov, sparts, riov, rparts);
    if (status == -1) {
        return ERR_IPC_SEND_FAILED;
    }

    if (out_reply_status != NULL) {
        *out_reply_status = status;
    }
    return ERR_OK;
}

static int run_invalid_message_test(int srv_coid, uint32_t timeout_sec)
{
    msg_header_t bad_hdr;
    msg_status_resp_t dummy_resp;
    iov_t siov[1];
    iov_t riov[1];

    memset(&bad_hdr, 0, sizeof(bad_hdr));
    bad_hdr.type       = (uint16_t)(_IO_MAX + 999U);
    bad_hdr.magic      = MSG_PROTOCOL_MAGIC;
    bad_hdr.version    = MSG_PROTOCOL_VERSION;
    bad_hdr.request_id = 9001U;

    SETIOV(&siov[0], &bad_hdr, sizeof(bad_hdr));
    SETIOV(&riov[0], &dummy_resp, sizeof(dummy_resp));

    printf("[client] Sending invalid message type 0x%04X...\n", bad_hdr.type);
    if (client_send_with_timeout(srv_coid, siov, 1, riov, 1, timeout_sec, NULL) == ERR_OK) {
        fprintf(stderr, "[client] ERROR: Server unexpectedly accepted invalid message type!\n");
        return EXIT_FAILURE;
    }

    if (errno != EBADMSG && errno != EINVAL) {
        fprintf(stderr, "[client] ERROR: Expected EBADMSG/EINVAL rejection, got errno=%d (%s)\n",
                errno, strerror(errno));
        return EXIT_FAILURE;
    }

    printf("[client] Verified: Server rejected invalid message type (errno=%d: %s)\n",
           errno, strerror(errno));
    return EXIT_SUCCESS;
}

static int run_small_payload_test(int srv_coid, uint32_t timeout_sec, notification_client_t *nc)
{
    sensor_batch_config_t cfg;
    sensor_batch_t batch;
    msg_submit_req_t req;
    msg_submit_ack_t ack;
    iov_t siov[2];
    iov_t riov[1];
    int rc;

    sensor_generator_default_config(&cfg);
    cfg.sample_count     = 64U; /* 64 * 32 = 2048 bytes (< 65536 bytes minimum) */
    cfg.allow_undersized = true;

    rc = sensor_generator_create_batch(&cfg, &batch);
    if (rc != ERR_OK) {
        fprintf(stderr, "[client] Failed to build small test batch: %s\n",
                agg_error_to_str((agg_error_t)rc));
        return EXIT_FAILURE;
    }

    memset(&req, 0, sizeof(req));
    protocol_init_header(&req.hdr, MSG_TYPE_SUBMIT_DATA, 9002U);
    req.sample_count      = batch.sample_count;
    req.payload_bytes     = batch.payload_bytes;
    req.moving_avg_window = DEFAULT_MOVING_AVG_WINDOW;
    req.payload_crc32     = batch.crc32;
    req.thresholds        = cfg.thresholds;

    if (notification_client_prepare_event(nc, srv_coid, req.hdr.request_id, &req.notify_event) != ERR_OK) {
        sensor_generator_free_batch(&batch);
        return EXIT_FAILURE;
    }

    SETIOV(&siov[0], &req, sizeof(req));
    SETIOV(&siov[1], batch.samples, batch.payload_bytes);
    SETIOV(&riov[0], &ack, sizeof(ack));

    printf("[client] Sending undersized payload (%u bytes < %u minimum)...\n",
           batch.payload_bytes, MIN_PAYLOAD_BYTES);

    rc = client_send_with_timeout(srv_coid, siov, 2, riov, 1, timeout_sec, NULL);
    notification_client_release_event(nc);
    sensor_generator_free_batch(&batch);

    if (rc == ERR_OK) {
        fprintf(stderr, "[client] ERROR: Server unexpectedly accepted undersized payload!\n");
        return EXIT_FAILURE;
    }

    if (errno != EMSGSIZE && errno != EINVAL) {
        fprintf(stderr, "[client] ERROR: Expected EMSGSIZE/EINVAL rejection, got errno=%d (%s)\n",
                errno, strerror(errno));
        return EXIT_FAILURE;
    }

    printf("[client] Verified: Server rejected undersized payload (errno=%d: %s)\n",
           errno, strerror(errno));
    return EXIT_SUCCESS;
}

static int run_remote_shutdown(int srv_coid, uint32_t timeout_sec)
{
    msg_header_t req;
    msg_status_resp_t resp;
    iov_t siov[1];
    iov_t riov[1];

    protocol_init_header(&req, MSG_TYPE_SHUTDOWN, 9999U);
    SETIOV(&siov[0], &req, sizeof(req));
    SETIOV(&riov[0], &resp, sizeof(resp));

    if (client_send_with_timeout(srv_coid, siov, 1, riov, 1, timeout_sec, NULL) != ERR_OK) {
        perror("[client] Remote shutdown MsgSendv");
        return EXIT_FAILURE;
    }
    printf("[client] Server acknowledged shutdown request (status=%s).\n",
           agg_error_to_str((agg_error_t)resp.status));
    return EXIT_SUCCESS;
}

static void print_processing_report(const msg_result_resp_t *resp,
                                    const worker_metrics_t metrics[THREAD_POOL_WORKERS],
                                    const anomaly_record_t anomalies[MAX_REPORTED_ANOMALIES],
                                    uint32_t injected_anomalies,
                                    double e2e_ms)
{
    uint32_t i;
    const sensor_summary_t *sum = &resp->summary;

    printf("\n================================================================================\n");
    printf(" QNX REAL-TIME SENSOR AGGREGATOR - REQUEST #%u REPORT\n", sum->request_id);
    printf("================================================================================\n");
    printf(" Status          : %s\n", agg_error_to_str((agg_error_t)sum->job_status));
    printf(" Payload Size    : %u bytes (%u samples)\n", sum->payload_bytes, sum->total_samples);
    printf(" Moving Avg Win  : %u samples\n", sum->moving_avg_window);
    printf(" Worker Threads  : %u\n", sum->worker_count);
    printf(" Anomalies Found : %u (client injected: %u, sample details returned: %u)\n",
           sum->total_anomalies, injected_anomalies, sum->reported_anomalies);
    printf(" Processing Time : %.3f ms (queue wait: %.3f ms, client E2E: %.3f ms)\n",
           (double)sum->total_processing_time_ns / (double)NS_PER_MS,
           (double)sum->queue_wait_time_ns / (double)NS_PER_MS,
           e2e_ms);

    printf("\n--- Per-Sensor Aggregated Statistics ---\n");
    printf("%-12s %7s %9s %10s %10s %10s %10s\n",
           "Sensor", "Count", "Anomalies", "Min", "Max", "Avg", "MovAvg");
    for (i = 0U; i < SENSOR_TYPE_COUNT; ++i) {
        const sensor_type_stats_t *st = &sum->per_sensor[i];
        printf("%-12s %7u %9u %10.2f %10.2f %10.2f %10.2f (%s)\n",
               sensor_type_name((sensor_type_t)i),
               st->sample_count,
               st->anomaly_count,
               st->min_value,
               st->max_value,
               st->average,
               st->filtered_average,
               sensor_type_unit((sensor_type_t)i));
    }

    printf("\n--- Worker Thread Pool Telemetry ---\n");
    printf("%-8s %-15s %9s %9s %12s %s\n",
           "Worker", "Slice Range", "Samples", "Anomalies", "Time (ms)", "Status");
    for (i = 0U; i < THREAD_POOL_WORKERS; ++i) {
        const worker_metrics_t *wm = &metrics[i];
        printf("Worker %-2u [%5u..%-5u) %9u %9u %12.3f %s\n",
               wm->worker_id,
               wm->start_index,
               wm->end_index,
               wm->samples_processed,
               wm->anomalies_detected,
               (double)wm->processing_time_ns / (double)NS_PER_MS,
               agg_error_to_str((agg_error_t)wm->status));
    }

    if (sum->reported_anomalies > 0U) {
        uint32_t show_count = (sum->reported_anomalies < 10U) ? sum->reported_anomalies : 10U;
        printf("\n--- Sample Anomaly Records (first %u of %u returned) ---\n",
               show_count, sum->reported_anomalies);
        for (i = 0U; i < show_count; ++i) {
            const anomaly_record_t *ar = &anomalies[i];
            printf("  seq=%-5u %-11s node=%u worker=%u raw=%8.2f %s (valid [%.1f, %.1f])\n",
                   ar->sequence_id,
                   sensor_type_name((sensor_type_t)ar->sensor_type),
                   ar->sensor_node_id,
                   ar->worker_id,
                   ar->raw_value,
                   sensor_type_unit((sensor_type_t)ar->sensor_type),
                   ar->min_limit,
                   ar->max_limit);
        }
    }
    printf("================================================================================\n\n");
}

static int run_sensor_request(int srv_coid,
                              notification_client_t *nc,
                              const client_opts_t *opts,
                              uint32_t request_id)
{
    sensor_batch_config_t cfg;
    sensor_batch_t batch;
    msg_submit_req_t submit_req;
    msg_submit_ack_t submit_ack;
    msg_result_req_t res_req;
    msg_result_resp_t res_resp;
    worker_metrics_t worker_metrics[THREAD_POOL_WORKERS];
    anomaly_record_t anomalies[MAX_REPORTED_ANOMALIES];
    iov_t siov[2];
    iov_t ack_iov[1];
    iov_t res_siov[1];
    iov_t res_riov[3];
    uint64_t t_start_ns;
    int32_t pulse_status = ERR_OK;
    int rc;

    sensor_generator_default_config(&cfg);
    cfg.sample_count    = opts->sample_count;
    cfg.seed            = (opts->seed == 0U) ? 0U : (opts->seed + request_id - 1U);
    cfg.anomaly_percent = opts->anomaly_percent;

    rc = sensor_generator_create_batch(&cfg, &batch);
    if (rc != ERR_OK) {
        fprintf(stderr, "[client] sensor_generator_create_batch failed: %s\n",
                agg_error_to_str((agg_error_t)rc));
        return rc;
    }

    t_start_ns = common_monotonic_ns();

    memset(&submit_req, 0, sizeof(submit_req));
    protocol_init_header(&submit_req.hdr, MSG_TYPE_SUBMIT_DATA, request_id);
    submit_req.sample_count      = batch.sample_count;
    submit_req.payload_bytes     = batch.payload_bytes;
    submit_req.moving_avg_window = opts->window_size;
    submit_req.payload_crc32     = batch.crc32;
    submit_req.thresholds        = cfg.thresholds;

    rc = notification_client_prepare_event(nc, srv_coid, request_id, &submit_req.notify_event);
    if (rc != ERR_OK) {
        fprintf(stderr, "[client] notification_client_prepare_event failed: %s\n",
                agg_error_to_str((agg_error_t)rc));
        sensor_generator_free_batch(&batch);
        return rc;
    }

    SETIOV(&siov[0], &submit_req, sizeof(submit_req));
    SETIOV(&siov[1], batch.samples, batch.payload_bytes);
    SETIOV(&ack_iov[0], &submit_ack, sizeof(submit_ack));

    if (opts->verbose) {
        printf("[client] Submitting req=%u: %u samples (%u bytes, CRC=0x%08X) via MsgSendv...\n",
               request_id, batch.sample_count, batch.payload_bytes, batch.crc32);
    }

    rc = client_send_with_timeout(srv_coid, siov, 2, ack_iov, 1, opts->timeout_sec, NULL);
    if (rc != ERR_OK) {
        fprintf(stderr, "[client] MsgSendv(SUBMIT_DATA) failed: %s (errno=%d: %s)\n",
                agg_error_to_str((agg_error_t)rc), errno, strerror(errno));
        notification_client_release_event(nc);
        sensor_generator_free_batch(&batch);
        return rc;
    }

    if (submit_ack.status != ERR_OK) {
        fprintf(stderr, "[client] Server rejected submission: %s\n",
                agg_error_to_str((agg_error_t)submit_ack.status));
        notification_client_release_event(nc);
        sensor_generator_free_batch(&batch);
        return submit_ack.status;
    }

    if (opts->verbose) {
        printf("[client] Server acknowledged %u bytes queued across %u workers; waiting for async pulse...\n",
               submit_ack.accepted_bytes, submit_ack.worker_count);
    }

    rc = notification_client_wait(nc, request_id, opts->timeout_sec, &pulse_status);
    notification_client_release_event(nc);
    if (rc != ERR_OK) {
        fprintf(stderr, "[client] Async notification wait failed: %s\n",
                agg_error_to_str((agg_error_t)rc));
        sensor_generator_free_batch(&batch);
        return rc;
    }

    if (opts->verbose) {
        printf("[client] Received async completion pulse for req=%u (status=%s); fetching results...\n",
               request_id, agg_error_to_str((agg_error_t)pulse_status));
    }

    memset(&res_req, 0, sizeof(res_req));
    memset(&res_resp, 0, sizeof(res_resp));
    memset(worker_metrics, 0, sizeof(worker_metrics));
    memset(anomalies, 0, sizeof(anomalies));

    protocol_init_header(&res_req.hdr, MSG_TYPE_GET_RESULT, request_id);
    SETIOV(&res_siov[0], &res_req, sizeof(res_req));
    SETIOV(&res_riov[0], &res_resp, sizeof(res_resp));
    SETIOV(&res_riov[1], worker_metrics, sizeof(worker_metrics));
    SETIOV(&res_riov[2], anomalies, sizeof(anomalies));

    rc = client_send_with_timeout(srv_coid, res_siov, 1, res_riov, 3, opts->timeout_sec, NULL);
    if (rc != ERR_OK) {
        fprintf(stderr, "[client] MsgSendv(GET_RESULT) failed: %s (errno=%d: %s)\n",
                agg_error_to_str((agg_error_t)rc), errno, strerror(errno));
        sensor_generator_free_batch(&batch);
        return rc;
    }

    double e2e_ms = (double)(common_monotonic_ns() - t_start_ns) / (double)NS_PER_MS;
    print_processing_report(&res_resp, worker_metrics, anomalies, batch.injected_anomalies, e2e_ms);

    sensor_generator_free_batch(&batch);
    return (res_resp.status == ERR_OK) ? ERR_OK : res_resp.status;
}

int main(int argc, char *argv[])
{
    client_opts_t opts;
    notification_client_t nc;
    int srv_coid = -1;
    int exit_code = EXIT_SUCCESS;
    uint32_t r;
    int i;
    int rc;

    memset(&opts, 0, sizeof(opts));
    opts.server_name     = DEFAULT_SERVER_NAME;
    opts.sample_count    = DEFAULT_SAMPLE_COUNT;
    opts.seed            = DEFAULT_RANDOM_SEED;
    opts.window_size     = DEFAULT_MOVING_AVG_WINDOW;
    opts.repeat_count    = 1U;
    opts.timeout_sec     = DEFAULT_CONNECT_TIMEOUT_SEC;
    opts.anomaly_percent = 2U;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-S") == 0 && (i + 1) < argc) {
            opts.server_name = argv[++i];
        } else if (strcmp(argv[i], "-n") == 0 && (i + 1) < argc) {
            opts.sample_count = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "-s") == 0 && (i + 1) < argc) {
            opts.seed = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "-w") == 0 && (i + 1) < argc) {
            opts.window_size = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "-r") == 0 && (i + 1) < argc) {
            opts.repeat_count = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "-t") == 0 && (i + 1) < argc) {
            opts.timeout_sec = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "-a") == 0 && (i + 1) < argc) {
            opts.anomaly_percent = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "-N") == 0) {
            opts.anomaly_percent = 0U;
        } else if (strcmp(argv[i], "--test-invalid-msg") == 0) {
            opts.test_invalid_msg = true;
        } else if (strcmp(argv[i], "--test-small-payload") == 0) {
            opts.test_small_payload = true;
        } else if (strcmp(argv[i], "--shutdown-server") == 0) {
            opts.shutdown_server = true;
        } else if (strcmp(argv[i], "-v") == 0) {
            opts.verbose = true;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        } else {
            fprintf(stderr, "[client] Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (opts.sample_count < MIN_SAMPLE_COUNT ||
        opts.window_size < MIN_MOVING_AVG_WINDOW ||
        opts.window_size > MAX_MOVING_AVG_WINDOW ||
        opts.repeat_count == 0U ||
        opts.anomaly_percent > 100U) {
        fprintf(stderr, "[client] Invalid argument range. Use -h for limits.\n");
        return EXIT_FAILURE;
    }

    rc = notification_client_init(&nc);
    if (rc != ERR_OK) {
        fprintf(stderr, "[client] notification_client_init failed: %s\n",
                agg_error_to_str((agg_error_t)rc));
        return EXIT_FAILURE;
    }

    rc = client_connect_with_timeout(opts.server_name, opts.timeout_sec, &srv_coid, opts.verbose);
    if (rc != ERR_OK) {
        notification_client_destroy(&nc);
        return EXIT_FAILURE;
    }

    if (opts.test_invalid_msg) {
        exit_code = run_invalid_message_test(srv_coid, opts.timeout_sec);
    } else if (opts.test_small_payload) {
        exit_code = run_small_payload_test(srv_coid, opts.timeout_sec, &nc);
    } else if (opts.shutdown_server) {
        exit_code = run_remote_shutdown(srv_coid, opts.timeout_sec);
    } else {
        for (r = 1U; r <= opts.repeat_count; ++r) {
            rc = run_sensor_request(srv_coid, &nc, &opts, r);
            if (rc != ERR_OK) {
                exit_code = EXIT_FAILURE;
                break;
            }
        }
    }

    if (name_close(srv_coid) == -1) {
        perror("[client] name_close");
        exit_code = EXIT_FAILURE;
    }
    notification_client_destroy(&nc);
    return exit_code;
}
