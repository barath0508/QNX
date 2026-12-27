#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "config.h"
#include "common.h"
#include "error_codes.h"
#include "protocol.h"

static int tests_run = 0;
static int tests_failed = 0;

#define ASSERT_TRUE(cond, msg) do { \
    tests_run++; \
    if (!(cond)) { \
        fprintf(stderr, "[FAIL] %s:%d: %s\n", __FILE__, __LINE__, (msg)); \
        tests_failed++; \
    } \
} while (0)

static void test_struct_sizes_and_crc(void)
{
    static const char vec[] = "123456789";
    uint32_t crc = common_crc32(vec, 9U);

    ASSERT_TRUE(sizeof(sensor_sample_t) == 32U, "sensor_sample_t is 32 bytes");
    ASSERT_TRUE(MIN_PAYLOAD_BYTES == 65536U, "MIN_PAYLOAD_BYTES is 65536");
    ASSERT_TRUE(DEFAULT_SAMPLE_COUNT * sizeof(sensor_sample_t) >= MIN_PAYLOAD_BYTES,
                "default payload >= 64 KB");
    ASSERT_TRUE(crc == 0xCBF43926U, "IEEE CRC-32 matches standard '123456789' vector");
}

static void test_header_and_submit_validation(void)
{
    msg_submit_req_t req;
    size_t valid_total;

    memset(&req, 0, sizeof(req));
    protocol_init_header(&req.hdr, MSG_TYPE_SUBMIT_DATA, 1U);
    req.sample_count      = DEFAULT_SAMPLE_COUNT;
    req.payload_bytes     = DEFAULT_SAMPLE_COUNT * (uint32_t)sizeof(sensor_sample_t);
    req.moving_avg_window = DEFAULT_MOVING_AVG_WINDOW;
    sensor_thresholds_init_default(&req.thresholds);
    valid_total = sizeof(msg_submit_req_t) + req.payload_bytes;

    ASSERT_TRUE(validate_message_header(&req.hdr) == ERR_OK, "valid SUBMIT header accepted");
    ASSERT_TRUE(validate_submit_request(&req, valid_total) == ERR_OK, "valid 64 KB submit accepted");

    /* Invalid message type */
    req.hdr.type = (uint16_t)(_IO_MAX + 999U);
    ASSERT_TRUE(validate_message_header(&req.hdr) == ERR_INVALID_MSG_TYPE,
                "unknown user message type rejected");
    req.hdr.type = _IO_CONNECT;
    ASSERT_TRUE(validate_message_header(&req.hdr) == ERR_INVALID_MSG_TYPE,
                "system message type <= _IO_MAX rejected");
    req.hdr.type = MSG_TYPE_SUBMIT_DATA;

    /* Bad magic & version */
    req.hdr.magic = 0xDEADBEEFU;
    ASSERT_TRUE(validate_message_header(&req.hdr) == ERR_INVALID_MSG_MAGIC, "bad magic rejected");
    req.hdr.magic = MSG_PROTOCOL_MAGIC;
    req.hdr.version = 99U;
    ASSERT_TRUE(validate_message_header(&req.hdr) == ERR_INVALID_MSG_VERSION, "bad version rejected");
    req.hdr.version = MSG_PROTOCOL_VERSION;

    /* Undersized payload (< 64 KB) */
    req.sample_count  = 64U;
    req.payload_bytes = 64U * (uint32_t)sizeof(sensor_sample_t);
    ASSERT_TRUE(validate_submit_request(&req, sizeof(req) + req.payload_bytes) == ERR_INVALID_SAMPLE_COUNT,
                "undersized sample count rejected");
    req.sample_count  = DEFAULT_SAMPLE_COUNT;
    req.payload_bytes = DEFAULT_SAMPLE_COUNT * (uint32_t)sizeof(sensor_sample_t);

    /* Mismatched total message length */
    ASSERT_TRUE(validate_submit_request(&req, valid_total - 32U) == ERR_INVALID_PAYLOAD_SIZE,
                "mismatched srcmsglen rejected");

    /* Invalid window */
    req.moving_avg_window = 0U;
    ASSERT_TRUE(validate_submit_request(&req, valid_total) == ERR_INVALID_WINDOW,
                "zero moving average window rejected");
    req.moving_avg_window = DEFAULT_MOVING_AVG_WINDOW;

    /* Invalid thresholds */
    req.thresholds.limits[SENSOR_TEMP].min_valid = 90.0;
    req.thresholds.limits[SENSOR_TEMP].max_valid = 10.0;
    ASSERT_TRUE(validate_submit_request(&req, valid_total) == ERR_INVALID_THRESHOLD,
                "inverted threshold range rejected");
}

static void test_error_strings(void)
{
    ASSERT_TRUE(strcmp(agg_error_to_str(ERR_OK), "ERR_OK") == 0, "ERR_OK string");
    ASSERT_TRUE(strcmp(agg_error_to_str(ERR_CONNECT_TIMEOUT), "ERR_CONNECT_TIMEOUT") == 0,
                "ERR_CONNECT_TIMEOUT string");
    ASSERT_TRUE(strcmp(agg_error_to_str((agg_error_t)-999), "ERR_UNKNOWN") == 0,
                "unknown error string fallback");
}

int main(void)
{
    printf("=== Running test_protocol ===\n");
    test_struct_sizes_and_crc();
    test_header_and_submit_validation();
    test_error_strings();

    printf("test_protocol summary: %d assertions run, %d failed\n", tests_run, tests_failed);
    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
