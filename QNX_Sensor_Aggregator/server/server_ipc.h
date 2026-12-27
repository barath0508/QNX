#ifndef SENSOR_AGG_SERVER_IPC_H
#define SENSOR_AGG_SERVER_IPC_H

#include <stdbool.h>
#include <stdint.h>
#include <pthread.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include "protocol.h"
#include "thread_pool.h"

/**
 * @file server_ipc.h
 * @brief QNX server IPC lifecycle, name_attach() management, IOV receive/read/reply,
 *        and synchronized concurrent job store.
 */

typedef enum {
    JOB_STATE_FREE       = 0,
    JOB_STATE_PROCESSING = 1,
    JOB_STATE_READY      = 2,
    JOB_STATE_FAILED     = 3
} job_state_t;

struct sensor_job {
    uint32_t            slot_index;
    job_state_t         state;
    uint32_t            request_id;
    rcvid_t             rcvid;
    int32_t             client_scoid;
    pid_t               client_pid;
    bool                client_disconnected;

    uint32_t            sample_count;
    uint32_t            payload_bytes;
    uint32_t            moving_avg_window;
    sensor_thresholds_t thresholds;
    struct sigevent     notify_event;

    sensor_sample_t    *samples;
    double             *filtered_values;

    uint64_t            submitted_ns;
    uint64_t            processing_start_ns;
    uint64_t            total_processing_ns;

    pthread_mutex_t     job_mutex;
    uint32_t            tasks_completed;
    uint32_t            tasks_failed;
    worker_metrics_t    worker_metrics[THREAD_POOL_WORKERS];
    sensor_type_stats_t worker_stats[THREAD_POOL_WORKERS][SENSOR_TYPE_COUNT];
    anomaly_record_t    worker_anomalies[THREAD_POOL_WORKERS][MAX_REPORTED_ANOMALIES];
    uint32_t            worker_anomaly_counts[THREAD_POOL_WORKERS];

    sensor_summary_t    summary;
    anomaly_record_t    anomalies[MAX_REPORTED_ANOMALIES];
    uint32_t            anomaly_count;
};

typedef struct {
    name_attach_t  *attach;
    char            attach_name[MAX_SERVER_NAME_LEN];
    bool            verbose;
    uint32_t        max_requests; /* 0 = unlimited */
    uint32_t        handled_requests;
    uint32_t        completed_jobs;

    pthread_mutex_t store_mutex;
    bool            store_mutex_init;
    sensor_job_t    jobs[MAX_CONCURRENT_JOBS];
    bool            job_mutex_init[MAX_CONCURRENT_JOBS];

    agg_thread_pool_t pool;
    bool              pool_init;
} server_ipc_ctx_t;

/**
 * @brief Register server name via name_attach(), initialize job store and thread pool.
 */
int server_ipc_init(server_ipc_ctx_t *ctx,
                    const char *attach_name,
                    uint32_t max_requests,
                    bool verbose);

/**
 * @brief Main MsgReceivev() loop servicing client requests and QNX kernel pulses.
 *        Exits cleanly when *stop_flag becomes non-zero or max_requests completes.
 */
int server_ipc_run(server_ipc_ctx_t *ctx, volatile int *stop_flag);

/**
 * @brief Completion callback invoked by thread_pool aggregator once all 4 workers finish.
 */
void server_ipc_on_job_complete(sensor_job_t *job, void *user_ctx);

/**
 * @brief Shut down thread pool, release all jobs/memory, and call name_detach().
 */
void server_ipc_destroy(server_ipc_ctx_t *ctx);

#endif /* SENSOR_AGG_SERVER_IPC_H */
