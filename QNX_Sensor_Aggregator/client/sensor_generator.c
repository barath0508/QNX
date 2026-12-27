#include <stdlib.h>
#include <string.h>
#include "sensor_generator.h"
#include "common.h"
#include "error_codes.h"

static uint32_t prng_next(uint32_t *state)
{
    uint32_t x = *state;
    if (x == 0U) {
        x = 0x9E3779B9U;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static double prng_unit(uint32_t *state)
{
    /* Returns uniform value in [0.0, 1.0) */
    return (double)(prng_next(state) & 0x00FFFFFFU) / (double)0x01000000U;
}

static double generate_normal_reading(sensor_type_t type, uint32_t seq, uint32_t *rng)
{
    double u = prng_unit(rng);
    double ripple = ((double)(seq % 17U) - 8.0) * 0.15;

    switch (type) {
    case SENSOR_TEMP:
        /* Normal band: ~22.0 to 52.0 deg C (limits 0..80) */
        return 22.0 + (u * 30.0) + ripple;
    case SENSOR_HUMIDITY:
        /* Normal band: ~32.0 to 72.0 % (limits 0..100) */
        return 32.0 + (u * 40.0) + ripple;
    case SENSOR_GAS:
        /* Normal band: ~120.0 to 580.0 ppm (limits 0..1000) */
        return 120.0 + (u * 460.0) + (ripple * 4.0);
    case SENSOR_PRESSURE:
        /* Normal band: ~985.0 to 1035.0 hPa (limits 900..1100) */
        return 985.0 + (u * 50.0) + ripple;
    default:
        return 0.0;
    }
}

static double generate_abnormal_reading(sensor_type_t type,
                                        const sensor_range_t *lim,
                                        uint32_t seq,
                                        uint32_t *rng)
{
    double span = lim->max_valid - lim->min_valid;
    double offset = 5.0 + (prng_unit(rng) * (span * 0.25));
    (void)type;

    if ((seq & 1U) == 0U) {
        return lim->max_valid + offset;
    }
    return lim->min_valid - offset;
}

void sensor_generator_default_config(sensor_batch_config_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    memset(cfg, 0, sizeof(*cfg));
    cfg->sample_count     = DEFAULT_SAMPLE_COUNT;
    cfg->seed             = DEFAULT_RANDOM_SEED;
    cfg->anomaly_percent  = 2U;
    cfg->allow_undersized = false;
    sensor_thresholds_init_default(&cfg->thresholds);
}

int sensor_generator_create_batch(const sensor_batch_config_t *cfg, sensor_batch_t *batch)
{
    uint64_t total_bytes;
    uint64_t base_ts_ns;
    uint32_t rng_state;
    uint32_t i;

    if (cfg == NULL || batch == NULL) {
        return ERR_INVALID_ARG;
    }

    memset(batch, 0, sizeof(*batch));

    if (!cfg->allow_undersized && cfg->sample_count < MIN_SAMPLE_COUNT) {
        return ERR_INVALID_SAMPLE_COUNT;
    }
    if (cfg->sample_count == 0U) {
        return ERR_INVALID_SAMPLE_COUNT;
    }
    if (cfg->sample_count > (MAX_PAYLOAD_BYTES / sizeof(sensor_sample_t))) {
        return ERR_INVALID_PAYLOAD_SIZE;
    }
    if (cfg->anomaly_percent > 100U) {
        return ERR_INVALID_ARG;
    }

    total_bytes = (uint64_t)cfg->sample_count * (uint64_t)sizeof(sensor_sample_t);
    if (!cfg->allow_undersized && total_bytes < MIN_PAYLOAD_BYTES) {
        return ERR_INVALID_PAYLOAD_SIZE;
    }

    batch->samples = (sensor_sample_t *)calloc(cfg->sample_count, sizeof(sensor_sample_t));
    if (batch->samples == NULL) {
        return ERR_OUT_OF_MEMORY;
    }

    rng_state = cfg->seed;
    if (rng_state == 0U) {
        uint64_t t = common_monotonic_ns();
        rng_state = (uint32_t)(t ^ (t >> 32)) | 1U;
        base_ts_ns = t;
    } else {
        /* Deterministic baseline timestamp when an explicit seed is supplied */
        base_ts_ns = 1000000000ULL + ((uint64_t)rng_state * 1000ULL);
    }
    batch->seed_used = rng_state;

    for (i = 0U; i < cfg->sample_count; ++i) {
        sensor_type_t stype = (sensor_type_t)(i % SENSOR_TYPE_COUNT);
        sensor_sample_t *s = &batch->samples[i];
        bool inject = false;

        if (cfg->anomaly_percent > 0U) {
            uint32_t draw = prng_next(&rng_state) % 100U;
            if (draw < cfg->anomaly_percent) {
                inject = true;
            }
        }

        s->sequence_id    = i;
        s->sensor_type    = (uint32_t)stype;
        s->timestamp_ns   = base_ts_ns + ((uint64_t)i * 100000ULL);
        s->sensor_node_id = 100U + (uint32_t)stype;

        if (inject) {
            s->value = generate_abnormal_reading(stype, &cfg->thresholds.limits[stype], i, &rng_state);
            s->flags = SAMPLE_FLAG_ANOMALY_INJECTED;
            batch->injected_anomalies++;
        } else {
            s->value = generate_normal_reading(stype, i, &rng_state);
            s->flags = SAMPLE_FLAG_NORMAL;
        }
    }

    batch->sample_count  = cfg->sample_count;
    batch->payload_bytes = (uint32_t)total_bytes;
    batch->crc32         = common_crc32(batch->samples, batch->payload_bytes);
    return ERR_OK;
}

void sensor_generator_free_batch(sensor_batch_t *batch)
{
    if (batch == NULL) {
        return;
    }
    free(batch->samples);
    memset(batch, 0, sizeof(*batch));
}
