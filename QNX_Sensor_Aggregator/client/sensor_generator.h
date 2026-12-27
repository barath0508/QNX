#ifndef SENSOR_AGG_SENSOR_GENERATOR_H
#define SENSOR_AGG_SENSOR_GENERATOR_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_data.h"

/**
 * @file sensor_generator.h
 * @brief Simulated industrial multi-sensor batch generator (>= 64 KB payloads).
 */

typedef struct {
    uint32_t            sample_count;
    uint32_t            seed;
    uint32_t            anomaly_percent; /* 0..100 percentage of samples forced out-of-bounds */
    bool                allow_undersized; /* false in normal mode; true only for negative tests */
    sensor_thresholds_t thresholds;
} sensor_batch_config_t;

typedef struct {
    sensor_sample_t *samples;
    uint32_t         sample_count;
    uint32_t         payload_bytes;
    uint32_t         injected_anomalies;
    uint32_t         crc32;
    uint32_t         seed_used;
} sensor_batch_t;

/**
 * @brief Populate default batch configuration (>= 64 KB, deterministic seed 42).
 */
void sensor_generator_default_config(sensor_batch_config_t *cfg);

/**
 * @brief Allocate and populate a simulated sensor batch for Temp, Humidity, Gas, Pressure.
 * @return ERR_OK on success, or negative agg_error_t on invalid arguments / OOM.
 */
int sensor_generator_create_batch(const sensor_batch_config_t *cfg, sensor_batch_t *batch);

/**
 * @brief Release memory owned by a sensor_batch_t. Safe to call on zeroed or freed batches.
 */
void sensor_generator_free_batch(sensor_batch_t *batch);

#endif /* SENSOR_AGG_SENSOR_GENERATOR_H */
