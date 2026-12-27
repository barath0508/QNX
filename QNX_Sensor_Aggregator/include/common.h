#ifndef SENSOR_AGG_COMMON_H
#define SENSOR_AGG_COMMON_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <time.h>

/**
 * @file common.h
 * @brief Shared utility macros and QNX-compatible monotonic timing helpers.
 */

#define ARRAY_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

#define NS_PER_SEC   1000000000ULL
#define NS_PER_MS    1000000ULL
#define NS_PER_US    1000ULL

/**
 * @brief Return current CLOCK_MONOTONIC timestamp in nanoseconds.
 * @return Monotonic nanoseconds, or 0 if clock_gettime() fails.
 */
uint64_t common_monotonic_ns(void);

/**
 * @brief Sleep for the requested number of milliseconds using nanosleep().
 *        Handles EINTR cleanly by continuing for remaining time when needed.
 */
int common_sleep_ms(uint32_t ms);

/**
 * @brief Compute IEEE 802.3 CRC-32 over a memory buffer.
 */
uint32_t common_crc32(const void *data, size_t len);

#endif /* SENSOR_AGG_COMMON_H */
