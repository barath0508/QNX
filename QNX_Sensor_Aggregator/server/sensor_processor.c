#include <float.h>
#include <math.h>
#include <string.h>
#include "sensor_processor.h"
#include "server_ipc.h"
#include "protocol.h"
#include "common.h"
#include "error_codes.h"

typedef struct {
    double   values[MAX_MOVING_AVG_WINDOW];
    double   running_sum;
    uint32_t head;
    uint32_t count;
    uint32_t capacity;
} ma_ring_t;

static void ma_ring_init(ma_ring_t *ring, uint32_t window_size)
{
    memset(ring, 0, sizeof(*ring));
    ring->capacity = (window_size < 1U) ? 1U :
                     ((window_size > MAX_MOVING_AVG_WINDOW) ? MAX_MOVING_AVG_WINDOW : window_size);
}

static double ma_ring_push(ma_ring_t *ring, double val)
{
    if (ring->count < ring->capacity) {
        uint32_t idx = (ring->head + ring->count) % ring->capacity;
        ring->values[idx] = val;
        ring->running_sum += val;
        ring->count++;
    } else {
        ring->running_sum -= ring->values[ring->head];
        ring->values[ring->head] = val;
        ring->running_sum += val;
        ring->head = (ring->head + 1U) % ring->capacity;
    }
    return ring->running_sum / (double)ring->count;
}

static void ma_prime_from_prefix(ma_ring_t rings[SENSOR_TYPE_COUNT],
                                 const sensor_sample_t *samples,
                                 uint32_t start_index,
                                 uint32_t window_size)
{
    uint32_t need = (window_size > 1U) ? (window_size - 1U) : 0U;
    double temp_hist[SENSOR_TYPE_COUNT][MAX_MOVING_AVG_WINDOW];
    uint32_t collected[SENSOR_TYPE_COUNT];
    uint32_t done_types = 0U;
    uint32_t s;
    uint32_t st;

    memset(temp_hist, 0, sizeof(temp_hist));
    memset(collected, 0, sizeof(collected));

    if (need == 0U || start_index == 0U) {
        return;
    }

    for (s = start_index; s > 0U && done_types < SENSOR_TYPE_COUNT;) {
        --s;
        uint32_t stype = samples[s].sensor_type;
        if (stype < SENSOR_TYPE_COUNT && collected[stype] < need) {
            temp_hist[stype][collected[stype]] = samples[s].value;
            collected[stype]++;
            if (collected[stype] == need) {
                done_types++;
            }
        }
    }

    /* Push collected prior samples in chronological order (oldest -> newest) */
    for (st = 0U; st < SENSOR_TYPE_COUNT; ++st) {
        uint32_t k = collected[st];
        while (k > 0U) {
            --k;
            (void)ma_ring_push(&rings[st], temp_hist[st][k]);
        }
    }
}

static void init_stats_accumulators(sensor_type_stats_t stats[SENSOR_TYPE_COUNT])
{
    uint32_t i;
    memset(stats, 0, sizeof(sensor_type_stats_t) * SENSOR_TYPE_COUNT);
    for (i = 0U; i < SENSOR_TYPE_COUNT; ++i) {
        stats[i].min_value    = DBL_MAX;
        stats[i].max_value    = -DBL_MAX;
        stats[i].filtered_min = DBL_MAX;
        stats[i].filtered_max = -DBL_MAX;
    }
}

int sensor_processor_process_slice(sensor_job_t *job,
                                   uint32_t worker_id,
                                   uint32_t start_index,
                                   uint32_t end_index)
{
    uint64_t t0_ns;
    uint64_t t1_ns;
    ma_ring_t rings[SENSOR_TYPE_COUNT];
    sensor_type_stats_t local_stats[SENSOR_TYPE_COUNT];
    anomaly_record_t local_anomalies[MAX_REPORTED_ANOMALIES];
    uint32_t local_anom_cap = 0U;
    uint32_t slice_anomalies = 0U;
    uint32_t i;
    int status = ERR_OK;

    if (job == NULL || job->samples == NULL || job->filtered_values == NULL ||
        worker_id >= THREAD_POOL_WORKERS || start_index > end_index ||
        end_index > job->sample_count) {
        return ERR_INVALID_ARG;
    }

    t0_ns = common_monotonic_ns();

    for (i = 0U; i < SENSOR_TYPE_COUNT; ++i) {
        ma_ring_init(&rings[i], job->moving_avg_window);
    }
    ma_prime_from_prefix(rings, job->samples, start_index, job->moving_avg_window);
    init_stats_accumulators(local_stats);
    memset(local_anomalies, 0, sizeof(local_anomalies));

    for (i = start_index; i < end_index; ++i) {
        const sensor_sample_t *s = &job->samples[i];
        if (validate_sensor_sample(s) != ERR_OK) {
            status = ERR_WORKER_FAILED;
            break;
        }

        uint32_t stype = s->sensor_type;
        double raw = s->value;
        double filt = ma_ring_push(&rings[stype], raw);
        const sensor_range_t *lim = &job->thresholds.limits[stype];
        sensor_type_stats_t *st = &local_stats[stype];

        job->filtered_values[i] = filt;

        st->sample_count++;
        st->sum += raw;
        /* Temporarily accumulate filtered sum in filtered_average until aggregation */
        st->filtered_average += filt;
        st->last_raw_value      = raw;
        st->last_filtered_value = filt;

        if (raw < st->min_value) {
            st->min_value = raw;
        }
        if (raw > st->max_value) {
            st->max_value = raw;
        }
        if (filt < st->filtered_min) {
            st->filtered_min = filt;
        }
        if (filt > st->filtered_max) {
            st->filtered_max = filt;
        }

        if (raw < lim->min_valid || raw > lim->max_valid) {
            st->anomaly_count++;
            slice_anomalies++;
            if (local_anom_cap < MAX_REPORTED_ANOMALIES) {
                anomaly_record_t *ar = &local_anomalies[local_anom_cap++];
                ar->sequence_id    = s->sequence_id;
                ar->sensor_type    = stype;
                ar->sensor_node_id = s->sensor_node_id;
                ar->worker_id      = worker_id;
                ar->raw_value      = raw;
                ar->filtered_value = filt;
                ar->min_limit      = lim->min_valid;
                ar->max_limit      = lim->max_valid;
            }
        }
    }

    t1_ns = common_monotonic_ns();

    pthread_mutex_lock(&job->job_mutex);
    memcpy(job->worker_stats[worker_id], local_stats, sizeof(local_stats));
    memcpy(job->worker_anomalies[worker_id], local_anomalies,
           (size_t)local_anom_cap * sizeof(anomaly_record_t));
    job->worker_anomaly_counts[worker_id] = local_anom_cap;

    job->worker_metrics[worker_id].worker_id          = worker_id;
    job->worker_metrics[worker_id].start_index        = start_index;
    job->worker_metrics[worker_id].end_index          = end_index;
    job->worker_metrics[worker_id].samples_processed  = (status == ERR_OK) ? (end_index - start_index) : 0U;
    job->worker_metrics[worker_id].anomalies_detected = slice_anomalies;
    job->worker_metrics[worker_id].processing_time_ns = (t1_ns >= t0_ns) ? (t1_ns - t0_ns) : 0ULL;
    job->worker_metrics[worker_id].status             = status;
    pthread_mutex_unlock(&job->job_mutex);

    return status;
}

int sensor_processor_aggregate_job(sensor_job_t *job)
{
    uint32_t w;
    uint32_t st;
    uint64_t end_ns;
    sensor_summary_t *sum;

    if (job == NULL) {
        return ERR_INVALID_ARG;
    }

    pthread_mutex_lock(&job->job_mutex);

    sum = &job->summary;
    memset(sum, 0, sizeof(*sum));
    memset(job->anomalies, 0, sizeof(job->anomalies));
    job->anomaly_count = 0U;

    sum->request_id        = job->request_id;
    sum->total_samples     = job->sample_count;
    sum->payload_bytes     = job->payload_bytes;
    sum->moving_avg_window = job->moving_avg_window;
    sum->worker_count      = THREAD_POOL_WORKERS;
    sum->job_status        = (job->tasks_failed == 0U) ? ERR_OK : ERR_WORKER_FAILED;

    for (st = 0U; st < SENSOR_TYPE_COUNT; ++st) {
        sensor_type_stats_t *dst = &sum->per_sensor[st];
        double filtered_sum = 0.0;
        bool has_samples = false;

        dst->min_value    = DBL_MAX;
        dst->max_value    = -DBL_MAX;
        dst->filtered_min = DBL_MAX;
        dst->filtered_max = -DBL_MAX;

        for (w = 0U; w < THREAD_POOL_WORKERS; ++w) {
            const sensor_type_stats_t *ws = &job->worker_stats[w][st];
            if (ws->sample_count == 0U) {
                continue;
            }
            has_samples = true;
            dst->sample_count  += ws->sample_count;
            dst->anomaly_count += ws->anomaly_count;
            dst->sum           += ws->sum;
            filtered_sum       += ws->filtered_average;

            if (ws->min_value < dst->min_value) {
                dst->min_value = ws->min_value;
            }
            if (ws->max_value > dst->max_value) {
                dst->max_value = ws->max_value;
            }
            if (ws->filtered_min < dst->filtered_min) {
                dst->filtered_min = ws->filtered_min;
            }
            if (ws->filtered_max > dst->filtered_max) {
                dst->filtered_max = ws->filtered_max;
            }
            dst->last_raw_value      = ws->last_raw_value;
            dst->last_filtered_value = ws->last_filtered_value;
        }

        if (has_samples && dst->sample_count > 0U) {
            dst->average          = dst->sum / (double)dst->sample_count;
            dst->filtered_average = filtered_sum / (double)dst->sample_count;
        } else {
            dst->min_value    = 0.0;
            dst->max_value    = 0.0;
            dst->filtered_min = 0.0;
            dst->filtered_max = 0.0;
        }

        sum->total_anomalies += dst->anomaly_count;
    }

    for (w = 0U; w < THREAD_POOL_WORKERS; ++w) {
        uint32_t k;
        for (k = 0U; k < job->worker_anomaly_counts[w]; ++k) {
            if (job->anomaly_count < MAX_REPORTED_ANOMALIES) {
                job->anomalies[job->anomaly_count++] = job->worker_anomalies[w][k];
            }
        }
    }
    sum->reported_anomalies = job->anomaly_count;

    end_ns = common_monotonic_ns();
    job->total_processing_ns = (end_ns >= job->processing_start_ns)
                               ? (end_ns - job->processing_start_ns)
                               : 0ULL;
    sum->total_processing_time_ns = job->total_processing_ns;
    sum->queue_wait_time_ns = (job->processing_start_ns >= job->submitted_ns)
                              ? (job->processing_start_ns - job->submitted_ns)
                              : 0ULL;

    pthread_mutex_unlock(&job->job_mutex);
    return sum->job_status;
}

int sensor_processor_compute_reference(const sensor_sample_t *samples,
                                       uint32_t sample_count,
                                       uint32_t window_size,
                                       const sensor_thresholds_t *thresholds,
                                       double *filtered_out,
                                       sensor_summary_t *summary_out,
                                       anomaly_record_t *anomalies_out,
                                       uint32_t *anomalies_count_out)
{
    ma_ring_t rings[SENSOR_TYPE_COUNT];
    double filtered_sum[SENSOR_TYPE_COUNT];
    uint32_t anom_cap = 0U;
    uint32_t i;

    if (samples == NULL || thresholds == NULL || summary_out == NULL || sample_count == 0U) {
        return ERR_INVALID_ARG;
    }
    if (window_size < MIN_MOVING_AVG_WINDOW || window_size > MAX_MOVING_AVG_WINDOW) {
        return ERR_INVALID_WINDOW;
    }
    if (validate_thresholds(thresholds) != ERR_OK) {
        return ERR_INVALID_THRESHOLD;
    }

    memset(summary_out, 0, sizeof(*summary_out));
    memset(filtered_sum, 0, sizeof(filtered_sum));
    init_stats_accumulators(summary_out->per_sensor);

    for (i = 0U; i < SENSOR_TYPE_COUNT; ++i) {
        ma_ring_init(&rings[i], window_size);
    }

    for (i = 0U; i < sample_count; ++i) {
        const sensor_sample_t *s = &samples[i];
        if (validate_sensor_sample(s) != ERR_OK) {
            return ERR_INVALID_ARG;
        }
        uint32_t stype = s->sensor_type;
        double raw = s->value;
        double filt = ma_ring_push(&rings[stype], raw);
        const sensor_range_t *lim = &thresholds->limits[stype];
        sensor_type_stats_t *st = &summary_out->per_sensor[stype];

        if (filtered_out != NULL) {
            filtered_out[i] = filt;
        }

        st->sample_count++;
        st->sum += raw;
        filtered_sum[stype] += filt;
        st->last_raw_value      = raw;
        st->last_filtered_value = filt;

        if (raw < st->min_value) st->min_value = raw;
        if (raw > st->max_value) st->max_value = raw;
        if (filt < st->filtered_min) st->filtered_min = filt;
        if (filt > st->filtered_max) st->filtered_max = filt;

        if (raw < lim->min_valid || raw > lim->max_valid) {
            st->anomaly_count++;
            summary_out->total_anomalies++;
            if (anomalies_out != NULL && anom_cap < MAX_REPORTED_ANOMALIES) {
                anomaly_record_t *ar = &anomalies_out[anom_cap++];
                ar->sequence_id    = s->sequence_id;
                ar->sensor_type    = stype;
                ar->sensor_node_id = s->sensor_node_id;
                ar->worker_id      = 0U;
                ar->raw_value      = raw;
                ar->filtered_value = filt;
                ar->min_limit      = lim->min_valid;
                ar->max_limit      = lim->max_valid;
            }
        }
    }

    for (i = 0U; i < SENSOR_TYPE_COUNT; ++i) {
        sensor_type_stats_t *st = &summary_out->per_sensor[i];
        if (st->sample_count > 0U) {
            st->average          = st->sum / (double)st->sample_count;
            st->filtered_average = filtered_sum[i] / (double)st->sample_count;
        } else {
            st->min_value    = 0.0;
            st->max_value    = 0.0;
            st->filtered_min = 0.0;
            st->filtered_max = 0.0;
        }
    }

    summary_out->total_samples      = sample_count;
    summary_out->payload_bytes      = sample_count * (uint32_t)sizeof(sensor_sample_t);
    summary_out->moving_avg_window  = window_size;
    summary_out->worker_count       = 1U;
    summary_out->reported_anomalies = anom_cap;
    summary_out->job_status         = ERR_OK;
    if (anomalies_count_out != NULL) {
        *anomalies_count_out = anom_cap;
    }

    return ERR_OK;
}
