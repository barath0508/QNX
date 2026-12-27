#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include "config.h"
#include "common.h"
#include "error_codes.h"
#include "sensor_data.h"
#include "sensor_processor.h"
#include "thread_pool.h"
#include "server_ipc.h"

static int tests_run = 0;
static int tests_failed = 0;

#define ASSERT_TRUE(cond, msg) do { \
    tests_run++; \
    if (!(cond)) { \
        fprintf(stderr, "[FAIL] %s:%d: %s\n", __FILE__, __LINE__, (msg)); \
        tests_failed++; \
    } \
} while (0)

#define ASSERT_NEAR(a, b, tol, msg) do { \
    tests_run++; \
    if (fabs((a) - (b)) > (tol)) { \
        fprintf(stderr, "[FAIL] %s:%d: %s (got=%.9f expected=%.9f)\n", \
                __FILE__, __LINE__, (msg), (a), (b)); \
        tests_failed++; \
    } \
} while (0)

typedef struct {
    pthread_mutex_t mu;
    pthread_cond_t  cv;
    uint32_t        completed_count;
    sensor_job_t   *last_job;
} test_sync_t;

static void on_test_job_complete(sensor_job_t *job, void *user_ctx)
{
    test_sync_t *sync = (test_sync_t *)user_ctx;
    pthread_mutex_lock(&sync->mu);
    sync->last_job = job;
    sync->completed_count++;
    pthread_cond_signal(&sync->cv);
    pthread_mutex_unlock(&sync->mu);
}

static void populate_analytical_dataset(sensor_sample_t *samples, uint32_t n)
{
    uint32_t i;
    for (i = 0U; i < n; ++i) {
        uint32_t k = i / SENSOR_TYPE_COUNT; /* 0..511 when n == 2048 */
        sensor_type_t st = (sensor_type_t)(i % SENSOR_TYPE_COUNT);

        samples[i].sequence_id    = i;
        samples[i].sensor_type    = (uint32_t)st;
        samples[i].timestamp_ns   = (uint64_t)i * 1000ULL;
        samples[i].sensor_node_id = 100U + (uint32_t)st;
        samples[i].flags          = SAMPLE_FLAG_NORMAL;

        switch (st) {
        case SENSOR_TEMP:
            samples[i].value = 20.0 + (0.05 * (double)k); /* [20.0 .. 45.55] */
            break;
        case SENSOR_HUMIDITY:
            samples[i].value = 40.0 + (0.05 * (double)k); /* [40.0 .. 65.55] */
            break;
        case SENSOR_GAS:
            samples[i].value = 200.0 + (0.5 * (double)k); /* [200.0 .. 455.5] */
            break;
        case SENSOR_PRESSURE:
            samples[i].value = 950.0 + (0.1 * (double)k); /* [950.0 .. 1001.1] */
            break;
        default:
            break;
        }
    }

    /* Inject 4 deterministic anomalies across different workers & sensor types */
    samples[12].value   = 95.0;   /* Worker 0, Temp (> 80) */
    samples[513].value  = -5.0;   /* Worker 1, Humidity (< 0) */
    samples[1026].value = 1500.0; /* Worker 2, Gas (> 1000) */
    samples[1603].value = 850.0;  /* Worker 3, Pressure (< 900) */
}

static void test_analytical_and_parallel_equivalence(void)
{
    const uint32_t N = DEFAULT_SAMPLE_COUNT; /* 2048 samples = 65536 bytes */
    const uint32_t W = 4U;
    sensor_sample_t *samples = (sensor_sample_t *)calloc(N, sizeof(sensor_sample_t));
    double *ref_filtered = (double *)calloc(N, sizeof(double));
    double *par_filtered = (double *)calloc(N, sizeof(double));
    sensor_summary_t ref_sum;
    anomaly_record_t ref_anoms[MAX_REPORTED_ANOMALIES];
    uint32_t ref_anom_cnt = 0U;
    sensor_thresholds_t thresholds;

    agg_thread_pool_t pool;
    test_sync_t sync;
    sensor_job_t job;
    uint32_t i;

    ASSERT_TRUE(samples != NULL && ref_filtered != NULL && par_filtered != NULL,
                "allocated analytical test buffers");

    sensor_thresholds_init_default(&thresholds);
    populate_analytical_dataset(samples, N);

    /* Independent analytical expectations for Temperature (512 samples, k=0..511, seq 12 -> 95.0) */
    double base_temp_sum = 512.0 * (20.0 + 45.55) * 0.5;
    double old_seq12_val = 20.0 + (0.05 * 3.0); /* 12 / 4 == 3 */
    double expected_temp_avg = (base_temp_sum - old_seq12_val + 95.0) / 512.0;

    /* Run single-threaded reference */
    ASSERT_TRUE(sensor_processor_compute_reference(samples, N, W, &thresholds,
                                                   ref_filtered, &ref_sum,
                                                   ref_anoms, &ref_anom_cnt) == ERR_OK,
                "reference computation succeeded");

    ASSERT_TRUE(ref_sum.total_samples == N, "reference sample count == 2048");
    ASSERT_TRUE(ref_sum.total_anomalies == 4U, "reference anomaly count == 4");
    ASSERT_NEAR(ref_sum.per_sensor[SENSOR_TEMP].average, expected_temp_avg, 1e-9,
                "reference temp avg matches analytical formula");
    ASSERT_NEAR(ref_sum.per_sensor[SENSOR_TEMP].min_value, 20.0, 1e-9, "temp min == 20.0");
    ASSERT_NEAR(ref_sum.per_sensor[SENSOR_TEMP].max_value, 95.0, 1e-9, "temp max == 95.0");
    ASSERT_NEAR(ref_sum.per_sensor[SENSOR_HUMIDITY].min_value, -5.0, 1e-9, "humidity min == -5.0");
    ASSERT_NEAR(ref_sum.per_sensor[SENSOR_GAS].max_value, 1500.0, 1e-9, "gas max == 1500.0");
    ASSERT_NEAR(ref_sum.per_sensor[SENSOR_PRESSURE].min_value, 850.0, 1e-9, "pressure min == 850.0");

    /* Verify exact 4-sample moving average at seq=12 (k=3): (20.0 + 20.05 + 20.10 + 95.0)/4 */
    double expected_ma_seq12 = (20.0 + 20.05 + 20.10 + 95.0) / 4.0;
    ASSERT_NEAR(ref_filtered[12], expected_ma_seq12, 1e-9,
                "moving average at seq=12 matches hand calculation");

    /* Run actual 4-worker persistent thread pool */
    memset(&sync, 0, sizeof(sync));
    ASSERT_TRUE(pthread_mutex_init(&sync.mu, NULL) == 0, "sync mutex init");
    ASSERT_TRUE(pthread_cond_init(&sync.cv, NULL) == 0, "sync cond init");

    ASSERT_TRUE(agg_thread_pool_init(&pool, on_test_job_complete, &sync, false) == ERR_OK,
                "4-worker thread pool initialized");

    memset(&job, 0, sizeof(job));
    ASSERT_TRUE(pthread_mutex_init(&job.job_mutex, NULL) == 0, "job mutex init");
    job.request_id        = 1U;
    job.sample_count      = N;
    job.payload_bytes     = N * (uint32_t)sizeof(sensor_sample_t);
    job.moving_avg_window = W;
    job.thresholds        = thresholds;
    job.samples           = samples;
    job.filtered_values   = par_filtered;
    job.submitted_ns      = common_monotonic_ns();

    ASSERT_TRUE(agg_thread_pool_submit_job(&pool, &job) == ERR_OK, "job submitted to 4 workers");

    pthread_mutex_lock(&sync.mu);
    while (sync.completed_count < 1U) {
        pthread_cond_wait(&sync.cv, &sync.mu);
    }
    pthread_mutex_unlock(&sync.mu);

    ASSERT_TRUE(job.summary.job_status == ERR_OK, "parallel job succeeded");
    ASSERT_TRUE(job.summary.worker_count == 4U, "4 worker threads participated");
    ASSERT_TRUE(job.summary.total_anomalies == 4U, "parallel anomaly count == 4");

    for (i = 0U; i < THREAD_POOL_WORKERS; ++i) {
        ASSERT_TRUE(job.worker_metrics[i].status == ERR_OK, "worker completed cleanly");
        ASSERT_TRUE(job.worker_metrics[i].samples_processed == 512U,
                    "each of 4 workers processed 512 samples");
        ASSERT_TRUE(job.worker_metrics[i].anomalies_detected == 1U,
                    "each worker detected its slice's anomaly");
    }

    for (i = 0U; i < SENSOR_TYPE_COUNT; ++i) {
        ASSERT_NEAR(job.summary.per_sensor[i].average,
                    ref_sum.per_sensor[i].average, 1e-9,
                    "parallel average matches single-threaded reference");
        ASSERT_NEAR(job.summary.per_sensor[i].min_value,
                    ref_sum.per_sensor[i].min_value, 1e-9,
                    "parallel min matches reference");
        ASSERT_NEAR(job.summary.per_sensor[i].max_value,
                    ref_sum.per_sensor[i].max_value, 1e-9,
                    "parallel max matches reference");
        ASSERT_NEAR(job.summary.per_sensor[i].filtered_average,
                    ref_sum.per_sensor[i].filtered_average, 1e-9,
                    "parallel moving-average mean matches reference");
    }

    for (i = 0U; i < N; ++i) {
        if (fabs(par_filtered[i] - ref_filtered[i]) > 1e-9) {
            ASSERT_NEAR(par_filtered[i], ref_filtered[i], 1e-9,
                        "boundary-primed parallel moving average equals reference");
            break;
        }
    }
    tests_run++; /* Record full-array equivalence check */

    /* Repeated sequential requests + worker failure test */
    uint32_t rep;
    for (rep = 2U; rep <= 6U; ++rep) {
        job.request_id = rep;
        ASSERT_TRUE(agg_thread_pool_submit_job(&pool, &job) == ERR_OK, "repeat job submitted");
        pthread_mutex_lock(&sync.mu);
        while (sync.completed_count < rep) {
            pthread_cond_wait(&sync.cv, &sync.mu);
        }
        pthread_mutex_unlock(&sync.mu);
        ASSERT_TRUE(job.summary.job_status == ERR_OK, "repeat job succeeded");
    }

    /* Inject NaN into slice 2 to verify worker failure handling */
    samples[1100].value = NAN;
    job.request_id = 7U;
    ASSERT_TRUE(agg_thread_pool_submit_job(&pool, &job) == ERR_OK, "faulty job submitted");
    pthread_mutex_lock(&sync.mu);
    while (sync.completed_count < 7U) {
        pthread_cond_wait(&sync.cv, &sync.mu);
    }
    pthread_mutex_unlock(&sync.mu);
    ASSERT_TRUE(job.summary.job_status == ERR_WORKER_FAILED,
                "worker failure propagated cleanly to summary status");
    ASSERT_TRUE(job.worker_metrics[2].status == ERR_WORKER_FAILED,
                "worker 2 flagged ERR_WORKER_FAILED on NaN sample");

    agg_thread_pool_destroy(&pool);
    pthread_mutex_destroy(&job.job_mutex);
    pthread_cond_destroy(&sync.cv);
    pthread_mutex_destroy(&sync.mu);
    free(samples);
    free(ref_filtered);
    free(par_filtered);
}

int main(void)
{
    printf("=== Running test_processor ===\n");
    test_analytical_and_parallel_equivalence();

    printf("test_processor summary: %d assertions run, %d failed\n", tests_run, tests_failed);
    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
