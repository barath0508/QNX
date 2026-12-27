#ifndef SENSOR_AGG_SENSOR_PROCESSOR_H
#define SENSOR_AGG_SENSOR_PROCESSOR_H

#include <stdint.h>
#include "sensor_data.h"

/**
 * @file sensor_processor.h
 * @brief Statistical analysis, moving average filtering, and anomaly detection routines.
 */

typedef struct sensor_job sensor_job_t;

/**
 * @brief Process one worker slice [start_index, end_index) of a sensor job.
 *        Reads immutable job->samples, writes disjoint job->filtered_values[start..end),
 *        and records slice statistics and timing into worker_id slots.
 */
int sensor_processor_process_slice(sensor_job_t *job,
                                   uint32_t worker_id,
                                   uint32_t start_index,
                                   uint32_t end_index);

/**
 * @brief Merge all worker slice outputs into job->summary and job->anomalies[].
 *        Called after all THREAD_POOL_WORKERS tasks have completed.
 */
int sensor_processor_aggregate_job(sensor_job_t *job);

/**
 * @brief Compute single-threaded reference summary for verification and unit testing.
 */
int sensor_processor_compute_reference(const sensor_sample_t *samples,
                                       uint32_t sample_count,
                                       uint32_t window_size,
                                       const sensor_thresholds_t *thresholds,
                                       double *filtered_out,
                                       sensor_summary_t *summary_out,
                                       anomaly_record_t *anomalies_out,
                                       uint32_t *anomalies_count_out);

#endif /* SENSOR_AGG_SENSOR_PROCESSOR_H */
