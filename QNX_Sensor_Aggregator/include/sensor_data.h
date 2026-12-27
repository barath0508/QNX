#ifndef SENSOR_AGG_SENSOR_DATA_H
#define SENSOR_AGG_SENSOR_DATA_H

#include <stdint.h>
#include "config.h"

/**
 * @file sensor_data.h
 * @brief Sensor sample structures, thresholds, per-sensor statistics, and worker metrics.
 */

typedef enum {
    SENSOR_TEMP     = 0,  /* Temperature (deg C) */
    SENSOR_HUMIDITY = 1,  /* Relative humidity (%) */
    SENSOR_GAS      = 2,  /* Gas concentration (ppm) */
    SENSOR_PRESSURE = 3,  /* Atmospheric/process pressure (hPa) */
    SENSOR_TYPE_COUNT = 4
} sensor_type_t;

/* Sample metadata flags */
#define SAMPLE_FLAG_NORMAL            0x00000000U
#define SAMPLE_FLAG_ANOMALY_INJECTED  0x00000001U

/**
 * @brief Fixed-size 32-byte sensor sample transferred in bulk payloads.
 *        Natural alignment ensures identical binary layout across client and server.
 */
typedef struct {
    uint32_t sequence_id;     /* 0-based sequence number within the batch */
    uint32_t sensor_type;     /* sensor_type_t */
    uint64_t timestamp_ns;    /* Sample timestamp (ns) */
    double   value;           /* Sensor measurement */
    uint32_t sensor_node_id;  /* Simulated industrial sensor node ID */
    uint32_t flags;           /* SAMPLE_FLAG_* */
} sensor_sample_t;

_Static_assert(sizeof(sensor_sample_t) == 32U,
               "sensor_sample_t must remain 32 bytes for 64 KB alignment");

/**
 * @brief Min/max inclusive range for a single sensor type.
 */
typedef struct {
    double min_valid;
    double max_valid;
} sensor_range_t;

/**
 * @brief Configurable threshold limits for all 4 simulated sensor channels.
 */
typedef struct {
    sensor_range_t limits[SENSOR_TYPE_COUNT];
} sensor_thresholds_t;

/**
 * @brief Aggregated statistical and filtered metrics for one sensor type.
 */
typedef struct {
    uint32_t sample_count;
    uint32_t anomaly_count;
    double   sum;
    double   average;
    double   min_value;
    double   max_value;
    double   filtered_average;
    double   filtered_min;
    double   filtered_max;
    double   last_raw_value;
    double   last_filtered_value;
} sensor_type_stats_t;

/**
 * @brief Individual worker thread execution telemetry.
 */
typedef struct {
    uint32_t worker_id;
    uint32_t start_index;
    uint32_t end_index;
    uint32_t samples_processed;
    uint32_t anomalies_detected;
    uint64_t processing_time_ns;
    int32_t  status;          /* ERR_OK or negative agg_error_t */
    uint32_t reserved;
} worker_metrics_t;

/**
 * @brief Compact detail record for a detected sensor anomaly.
 */
typedef struct {
    uint32_t sequence_id;
    uint32_t sensor_type;
    uint32_t sensor_node_id;
    uint32_t worker_id;
    double   raw_value;
    double   filtered_value;
    double   min_limit;
    double   max_limit;
} anomaly_record_t;

/**
 * @brief Global aggregated summary returned by the server for a completed batch.
 */
typedef struct {
    uint32_t            request_id;
    uint32_t            total_samples;
    uint32_t            total_anomalies;
    uint32_t            reported_anomalies;
    uint32_t            payload_bytes;
    uint32_t            moving_avg_window;
    uint32_t            worker_count;
    int32_t             job_status;       /* ERR_OK or negative agg_error_t */
    uint64_t            total_processing_time_ns;
    uint64_t            queue_wait_time_ns;
    sensor_type_stats_t per_sensor[SENSOR_TYPE_COUNT];
} sensor_summary_t;

/**
 * @brief Populate default demonstration thresholds into a sensor_thresholds_t struct.
 */
void sensor_thresholds_init_default(sensor_thresholds_t *thresholds);

/**
 * @brief Return short printable sensor name and unit strings.
 */
const char *sensor_type_name(sensor_type_t type);
const char *sensor_type_unit(sensor_type_t type);

#endif /* SENSOR_AGG_SENSOR_DATA_H */
