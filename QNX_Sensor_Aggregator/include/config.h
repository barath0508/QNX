#ifndef SENSOR_AGG_CONFIG_H
#define SENSOR_AGG_CONFIG_H

/**
 * @file config.h
 * @brief Compile-time configuration defaults for QNX Real-Time Sensor Data Aggregator.
 */

/* Default QNX name_attach() / name_open() service name under /dev/name/local/ */
#define DEFAULT_SERVER_NAME            "sensor_aggregator"
#define MAX_SERVER_NAME_LEN            64U

/* Minimum and maximum sensor payload sizes (REQ-4: minimum 64 KB = 65536 bytes) */
#define MIN_PAYLOAD_BYTES              65536U
#define MAX_PAYLOAD_BYTES              (16U * 1024U * 1024U) /* 16 MB upper safety bound */

/* 2048 samples * 32 bytes/sample = 65536 bytes (exact 64 KB minimum) */
#define DEFAULT_SAMPLE_COUNT           2048U
#define MIN_SAMPLE_COUNT               (MIN_PAYLOAD_BYTES / 32U)

/* Client connection & IPC timeout defaults (REQ-6: 10-second connection timeout) */
#define DEFAULT_CONNECT_TIMEOUT_SEC    10U
#define DEFAULT_NOTIFY_TIMEOUT_SEC     10U
#define DEFAULT_IPC_TIMEOUT_SEC        10U
#define CONNECT_RETRY_INTERVAL_MS      100U

/* Persistent worker thread pool configuration (REQ-11: at least 4 worker threads) */
#define THREAD_POOL_WORKERS            4U
#define MAX_QUEUED_JOBS                16U
#define MAX_CONCURRENT_JOBS            16U

/* Moving average filter window bounds */
#define DEFAULT_MOVING_AVG_WINDOW      8U
#define MIN_MOVING_AVG_WINDOW          1U
#define MAX_MOVING_AVG_WINDOW          64U

/* Maximum anomaly detail records returned per job summary */
#define MAX_REPORTED_ANOMALIES         32U

/* Default deterministic PRNG seed (0 = use monotonic clock entropy) */
#define DEFAULT_RANDOM_SEED            42U

/* Default demonstration anomaly thresholds (NOT calibrated industrial safety limits) */
#define DEFAULT_TEMP_MIN_C             0.0
#define DEFAULT_TEMP_MAX_C             80.0
#define DEFAULT_HUMIDITY_MIN_PCT       0.0
#define DEFAULT_HUMIDITY_MAX_PCT       100.0
#define DEFAULT_GAS_MIN_PPM            0.0
#define DEFAULT_GAS_MAX_PPM            1000.0
#define DEFAULT_PRESSURE_MIN_HPA       900.0
#define DEFAULT_PRESSURE_MAX_HPA       1100.0

#endif /* SENSOR_AGG_CONFIG_H */
