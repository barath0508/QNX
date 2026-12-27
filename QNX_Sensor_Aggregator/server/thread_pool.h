#ifndef SENSOR_AGG_THREAD_POOL_H
#define SENSOR_AGG_THREAD_POOL_H

#include <stdbool.h>
#include <stdint.h>
#include <pthread.h>
#include "config.h"

/**
 * @file thread_pool.h
 * @brief Persistent 4-worker POSIX thread pool with mutex & condition-variable
 *        synchronization and dedicated completion aggregator thread.
 */

typedef struct sensor_job sensor_job_t;
typedef struct agg_thread_pool agg_thread_pool_t;
typedef void (*job_completion_cb_t)(sensor_job_t *job, void *user_ctx);

typedef struct {
    sensor_job_t *job;
    uint32_t      worker_slot;
    uint32_t      start_index;
    uint32_t      end_index;
} worker_task_t;

typedef struct {
    agg_thread_pool_t *pool;
    uint32_t           worker_id;
} worker_thread_arg_t;

struct agg_thread_pool {
    pthread_mutex_t     lock;
    pthread_cond_t      task_available;
    pthread_cond_t      job_completed;
    pthread_cond_t      worker_ready;

    bool                lock_init;
    bool                task_cond_init;
    bool                done_cond_init;
    bool                ready_cond_init;

    pthread_t           workers[THREAD_POOL_WORKERS];
    pthread_t           aggregator;
    worker_thread_arg_t worker_args[THREAD_POOL_WORKERS];
    bool                workers_created[THREAD_POOL_WORKERS];
    bool                aggregator_created;
    uint32_t            ready_count;

    worker_task_t       task_queue[MAX_QUEUED_JOBS * THREAD_POOL_WORKERS];
    uint32_t            q_head;
    uint32_t            q_tail;
    uint32_t            q_count;

    sensor_job_t       *done_queue[MAX_QUEUED_JOBS];
    uint32_t            done_head;
    uint32_t            done_tail;
    uint32_t            done_count;

    bool                shutdown;
    bool                verbose;
    job_completion_cb_t completion_cb;
    void               *completion_ctx;
};

/**
 * @brief Initialize mutexes/condvars and spawn 4 worker threads + 1 aggregator thread.
 */
int agg_thread_pool_init(agg_thread_pool_t *pool,
                         job_completion_cb_t completion_cb,
                         void *completion_ctx,
                         bool verbose);

/**
 * @brief Partition a job across THREAD_POOL_WORKERS slices and enqueue tasks safely.
 */
int agg_thread_pool_submit_job(agg_thread_pool_t *pool, sensor_job_t *job);

/**
 * @brief Signal shutdown, wake all threads, join them, and destroy sync primitives.
 */
void agg_thread_pool_destroy(agg_thread_pool_t *pool);

#endif /* SENSOR_AGG_THREAD_POOL_H */
