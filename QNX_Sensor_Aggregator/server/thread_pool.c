#include <stdio.h>
#include <string.h>
#include "thread_pool.h"
#include "server_ipc.h"
#include "sensor_processor.h"
#include "common.h"
#include "error_codes.h"

static void *worker_thread_entry(void *arg)
{
    worker_thread_arg_t *warg = (worker_thread_arg_t *)arg;
    agg_thread_pool_t *pool = warg->pool;
    uint32_t worker_id = warg->worker_id;

    if (pool->verbose) {
        printf("[pool] Worker thread %u started (tid=%lu)\n",
               worker_id, (unsigned long)pthread_self());
    }

    pthread_mutex_lock(&pool->lock);
    pool->ready_count++;
    pthread_cond_signal(&pool->worker_ready);

    while (1) {
        while (pool->q_count == 0U && !pool->shutdown) {
            pthread_cond_wait(&pool->task_available, &pool->lock);
        }

        if (pool->shutdown) {
            pthread_mutex_unlock(&pool->lock);
            break;
        }

        worker_task_t task = pool->task_queue[pool->q_head];
        pool->q_head = (pool->q_head + 1U) % (uint32_t)ARRAY_LEN(pool->task_queue);
        pool->q_count--;
        pthread_mutex_unlock(&pool->lock);

        int rc = sensor_processor_process_slice(task.job,
                                                task.worker_slot,
                                                task.start_index,
                                                task.end_index);

        bool all_done = false;
        pthread_mutex_lock(&task.job->job_mutex);
        if (rc != ERR_OK) {
            task.job->tasks_failed++;
            task.job->worker_metrics[task.worker_slot].status = rc;
        }
        task.job->tasks_completed++;
        all_done = (task.job->tasks_completed == THREAD_POOL_WORKERS);
        pthread_mutex_unlock(&task.job->job_mutex);

        if (all_done) {
            pthread_mutex_lock(&pool->lock);
            if (!pool->shutdown && pool->done_count < (uint32_t)ARRAY_LEN(pool->done_queue)) {
                pool->done_queue[pool->done_tail] = task.job;
                pool->done_tail = (pool->done_tail + 1U) % (uint32_t)ARRAY_LEN(pool->done_queue);
                pool->done_count++;
                pthread_cond_signal(&pool->job_completed);
            }
            pthread_mutex_unlock(&pool->lock);
        }

        pthread_mutex_lock(&pool->lock);
    }

    return NULL;
}

static void *aggregator_thread_entry(void *arg)
{
    agg_thread_pool_t *pool = (agg_thread_pool_t *)arg;

    if (pool->verbose) {
        printf("[pool] Aggregator thread started (tid=%lu)\n",
               (unsigned long)pthread_self());
    }

    while (1) {
        pthread_mutex_lock(&pool->lock);
        while (pool->done_count == 0U && !pool->shutdown) {
            pthread_cond_wait(&pool->job_completed, &pool->lock);
        }

        if (pool->shutdown) {
            pthread_mutex_unlock(&pool->lock);
            break;
        }

        sensor_job_t *job = pool->done_queue[pool->done_head];
        pool->done_head = (pool->done_head + 1U) % (uint32_t)ARRAY_LEN(pool->done_queue);
        pool->done_count--;
        pthread_mutex_unlock(&pool->lock);

        if (job != NULL) {
            (void)sensor_processor_aggregate_job(job);
            if (pool->completion_cb != NULL) {
                pool->completion_cb(job, pool->completion_ctx);
            }
        }
    }

    return NULL;
}

int agg_thread_pool_init(agg_thread_pool_t *pool,
                         job_completion_cb_t completion_cb,
                         void *completion_ctx,
                         bool verbose)
{
    uint32_t i;
    int rc;

    if (pool == NULL || completion_cb == NULL) {
        return ERR_INVALID_ARG;
    }

    memset(pool, 0, sizeof(*pool));
    pool->completion_cb  = completion_cb;
    pool->completion_ctx = completion_ctx;
    pool->verbose        = verbose;

    rc = pthread_mutex_init(&pool->lock, NULL);
    if (rc != 0) {
        fprintf(stderr, "[pool] pthread_mutex_init failed: %s\n", strerror(rc));
        return ERR_THREAD_POOL_FAIL;
    }
    pool->lock_init = true;

    rc = pthread_cond_init(&pool->task_available, NULL);
    if (rc != 0) {
        fprintf(stderr, "[pool] pthread_cond_init(task_available) failed: %s\n", strerror(rc));
        agg_thread_pool_destroy(pool);
        return ERR_THREAD_POOL_FAIL;
    }
    pool->task_cond_init = true;

    rc = pthread_cond_init(&pool->job_completed, NULL);
    if (rc != 0) {
        fprintf(stderr, "[pool] pthread_cond_init(job_completed) failed: %s\n", strerror(rc));
        agg_thread_pool_destroy(pool);
        return ERR_THREAD_POOL_FAIL;
    }
    pool->done_cond_init = true;

    rc = pthread_cond_init(&pool->worker_ready, NULL);
    if (rc != 0) {
        fprintf(stderr, "[pool] pthread_cond_init(worker_ready) failed: %s\n", strerror(rc));
        agg_thread_pool_destroy(pool);
        return ERR_THREAD_POOL_FAIL;
    }
    pool->ready_cond_init = true;

    for (i = 0U; i < THREAD_POOL_WORKERS; ++i) {
        char tname[32];
        pool->worker_args[i].pool      = pool;
        pool->worker_args[i].worker_id = i;

        rc = pthread_create(&pool->workers[i], NULL, worker_thread_entry, &pool->worker_args[i]);
        if (rc != 0) {
            fprintf(stderr, "[pool] pthread_create(worker %u) failed: %s\n", i, strerror(rc));
            agg_thread_pool_destroy(pool);
            return ERR_THREAD_POOL_FAIL;
        }
        pool->workers_created[i] = true;

        snprintf(tname, sizeof(tname), "sensor_wrk_%u", i);
        (void)pthread_setname_np(pool->workers[i], tname);
    }

    /* Wait until all 4 worker threads have entered their wait loop */
    pthread_mutex_lock(&pool->lock);
    while (pool->ready_count < THREAD_POOL_WORKERS && !pool->shutdown) {
        pthread_cond_wait(&pool->worker_ready, &pool->lock);
    }
    pthread_mutex_unlock(&pool->lock);

    rc = pthread_create(&pool->aggregator, NULL, aggregator_thread_entry, pool);
    if (rc != 0) {
        fprintf(stderr, "[pool] pthread_create(aggregator) failed: %s\n", strerror(rc));
        agg_thread_pool_destroy(pool);
        return ERR_THREAD_POOL_FAIL;
    }
    pool->aggregator_created = true;
    (void)pthread_setname_np(pool->aggregator, "sensor_agg");

    return ERR_OK;
}

int agg_thread_pool_submit_job(agg_thread_pool_t *pool, sensor_job_t *job)
{
    uint32_t base_count;
    uint32_t remainder;
    uint32_t start_idx = 0U;
    uint32_t w;

    if (pool == NULL || job == NULL || job->sample_count < THREAD_POOL_WORKERS) {
        return ERR_INVALID_ARG;
    }

    pthread_mutex_lock(&job->job_mutex);
    job->processing_start_ns = common_monotonic_ns();
    job->tasks_completed     = 0U;
    job->tasks_failed        = 0U;
    pthread_mutex_unlock(&job->job_mutex);

    pthread_mutex_lock(&pool->lock);
    if (pool->shutdown) {
        pthread_mutex_unlock(&pool->lock);
        return ERR_SHUTDOWN;
    }

    if ((pool->q_count + THREAD_POOL_WORKERS) > (uint32_t)ARRAY_LEN(pool->task_queue)) {
        pthread_mutex_unlock(&pool->lock);
        return ERR_QUEUE_FULL;
    }

    base_count = job->sample_count / THREAD_POOL_WORKERS;
    remainder  = job->sample_count % THREAD_POOL_WORKERS;

    for (w = 0U; w < THREAD_POOL_WORKERS; ++w) {
        uint32_t count_w = base_count + ((w < remainder) ? 1U : 0U);
        worker_task_t *slot = &pool->task_queue[pool->q_tail];

        slot->job         = job;
        slot->worker_slot = w;
        slot->start_index = start_idx;
        slot->end_index   = start_idx + count_w;

        pool->q_tail = (pool->q_tail + 1U) % (uint32_t)ARRAY_LEN(pool->task_queue);
        pool->q_count++;
        start_idx += count_w;
    }

    pthread_cond_broadcast(&pool->task_available);
    pthread_mutex_unlock(&pool->lock);
    return ERR_OK;
}

void agg_thread_pool_destroy(agg_thread_pool_t *pool)
{
    uint32_t i;

    if (pool == NULL) {
        return;
    }

    if (pool->lock_init) {
        pthread_mutex_lock(&pool->lock);
        pool->shutdown = true;
        if (pool->task_cond_init) {
            pthread_cond_broadcast(&pool->task_available);
        }
        if (pool->done_cond_init) {
            pthread_cond_broadcast(&pool->job_completed);
        }
        if (pool->ready_cond_init) {
            pthread_cond_broadcast(&pool->worker_ready);
        }
        pthread_mutex_unlock(&pool->lock);
    }

    for (i = 0U; i < THREAD_POOL_WORKERS; ++i) {
        if (pool->workers_created[i]) {
            (void)pthread_join(pool->workers[i], NULL);
            pool->workers_created[i] = false;
        }
    }

    if (pool->aggregator_created) {
        (void)pthread_join(pool->aggregator, NULL);
        pool->aggregator_created = false;
    }

    if (pool->ready_cond_init) {
        pthread_cond_destroy(&pool->worker_ready);
        pool->ready_cond_init = false;
    }
    if (pool->done_cond_init) {
        pthread_cond_destroy(&pool->job_completed);
        pool->done_cond_init = false;
    }
    if (pool->task_cond_init) {
        pthread_cond_destroy(&pool->task_available);
        pool->task_cond_init = false;
    }
    if (pool->lock_init) {
        pthread_mutex_destroy(&pool->lock);
        pool->lock_init = false;
    }
}
