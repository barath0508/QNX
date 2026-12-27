#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "config.h"
#include "error_codes.h"
#include "sensor_data.h"
#include "sensor_generator.h"

static int tests_run = 0;
static int tests_failed = 0;

#define ASSERT_TRUE(cond, msg) do { \
    tests_run++; \
    if (!(cond)) { \
        fprintf(stderr, "[FAIL] %s:%d: %s\n", __FILE__, __LINE__, (msg)); \
        tests_failed++; \
    } \
} while (0)

static void test_default_64kb_batch(void)
{
    sensor_batch_config_t cfg;
    sensor_batch_t batch;
    uint32_t counts[SENSOR_TYPE_COUNT] = {0, 0, 0, 0};
    uint32_t i;
    int rc;

    sensor_generator_default_config(&cfg);
    rc = sensor_generator_create_batch(&cfg, &batch);
    ASSERT_TRUE(rc == ERR_OK, "default batch creation succeeds");
    ASSERT_TRUE(batch.sample_count == 2048U, "default batch has 2048 samples");
    ASSERT_TRUE(batch.payload_bytes == 65536U, "default payload is exact 65536 bytes (64 KB)");
    ASSERT_TRUE(batch.samples != NULL, "samples pointer is allocated");

    for (i = 0U; i < batch.sample_count; ++i) {
        ASSERT_TRUE(batch.samples[i].sequence_id == i, "sequence_id is monotonic");
        ASSERT_TRUE(batch.samples[i].sensor_type < SENSOR_TYPE_COUNT, "valid sensor_type");
        ASSERT_TRUE(isfinite(batch.samples[i].value), "reading is finite");
        counts[batch.samples[i].sensor_type]++;
    }

    for (i = 0U; i < SENSOR_TYPE_COUNT; ++i) {
        ASSERT_TRUE(counts[i] == 512U, "equal 512-sample distribution per sensor type");
    }

    sensor_generator_free_batch(&batch);
    ASSERT_TRUE(batch.samples == NULL && batch.payload_bytes == 0U, "batch freed cleanly");
}

static void test_deterministic_seed(void)
{
    sensor_batch_config_t cfg;
    sensor_batch_t b1, b2, b3;

    sensor_generator_default_config(&cfg);
    cfg.seed = 12345U;
    ASSERT_TRUE(sensor_generator_create_batch(&cfg, &b1) == ERR_OK, "batch b1 created");
    ASSERT_TRUE(sensor_generator_create_batch(&cfg, &b2) == ERR_OK, "batch b2 created");

    cfg.seed = 54321U;
    ASSERT_TRUE(sensor_generator_create_batch(&cfg, &b3) == ERR_OK, "batch b3 created");

    ASSERT_TRUE(b1.crc32 == b2.crc32, "same seed yields identical CRC32");
    ASSERT_TRUE(b1.injected_anomalies == b2.injected_anomalies, "same seed yields same anomaly count");
    ASSERT_TRUE(memcmp(b1.samples, b2.samples, b1.payload_bytes) == 0,
                "samples match byte-for-byte for identical seed");
    ASSERT_TRUE(b1.crc32 != b3.crc32, "different seed yields different payload CRC32");

    sensor_generator_free_batch(&b1);
    sensor_generator_free_batch(&b2);
    sensor_generator_free_batch(&b3);
}

static void test_normal_and_anomaly_modes(void)
{
    sensor_batch_config_t cfg;
    sensor_batch_t normal_batch, anom_batch;
    uint32_t out_of_range = 0U;
    uint32_t i;

    sensor_generator_default_config(&cfg);
    cfg.anomaly_percent = 0U;
    ASSERT_TRUE(sensor_generator_create_batch(&cfg, &normal_batch) == ERR_OK, "normal batch created");
    ASSERT_TRUE(normal_batch.injected_anomalies == 0U, "zero anomalies injected when rate is 0%");

    for (i = 0U; i < normal_batch.sample_count; ++i) {
        uint32_t st = normal_batch.samples[i].sensor_type;
        double v = normal_batch.samples[i].value;
        if (v < cfg.thresholds.limits[st].min_valid || v > cfg.thresholds.limits[st].max_valid) {
            out_of_range++;
        }
    }
    ASSERT_TRUE(out_of_range == 0U, "normal batch stays strictly within configured thresholds");

    cfg.anomaly_percent = 10U;
    ASSERT_TRUE(sensor_generator_create_batch(&cfg, &anom_batch) == ERR_OK, "anomaly batch created");
    ASSERT_TRUE(anom_batch.injected_anomalies > 0U, "anomalies injected when rate is 10%");

    out_of_range = 0U;
    for (i = 0U; i < anom_batch.sample_count; ++i) {
        uint32_t st = anom_batch.samples[i].sensor_type;
        double v = anom_batch.samples[i].value;
        if (v < cfg.thresholds.limits[st].min_valid || v > cfg.thresholds.limits[st].max_valid) {
            out_of_range++;
        }
    }
    ASSERT_TRUE(out_of_range == anom_batch.injected_anomalies,
                "injected anomalies match actual out-of-range sample count");

    sensor_generator_free_batch(&normal_batch);
    sensor_generator_free_batch(&anom_batch);
}

static void test_invalid_configs(void)
{
    sensor_batch_config_t cfg;
    sensor_batch_t batch;

    ASSERT_TRUE(sensor_generator_create_batch(NULL, &batch) == ERR_INVALID_ARG,
                "NULL cfg rejected");
    sensor_generator_default_config(&cfg);
    ASSERT_TRUE(sensor_generator_create_batch(&cfg, NULL) == ERR_INVALID_ARG,
                "NULL batch rejected");

    cfg.sample_count = 100U;
    cfg.allow_undersized = false;
    ASSERT_TRUE(sensor_generator_create_batch(&cfg, &batch) == ERR_INVALID_SAMPLE_COUNT,
                "undersized batch rejected when allow_undersized=false");

    cfg.sample_count = DEFAULT_SAMPLE_COUNT;
    cfg.anomaly_percent = 101U;
    ASSERT_TRUE(sensor_generator_create_batch(&cfg, &batch) == ERR_INVALID_ARG,
                "anomaly_percent > 100 rejected");
}

int main(void)
{
    printf("=== Running test_sensor ===\n");
    test_default_64kb_batch();
    test_deterministic_seed();
    test_normal_and_anomaly_modes();
    test_invalid_configs();

    printf("test_sensor summary: %d assertions run, %d failed\n", tests_run, tests_failed);
    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
