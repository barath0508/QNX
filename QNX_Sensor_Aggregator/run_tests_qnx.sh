#!/bin/sh
# QNX 8.0 x86_64 Target Verification Suite (executes all 18 tests on QNX VM)

BIN_DIR="${1:-build/x86_64-debug}"
PASS=0
FAIL=0

pass() {
    echo "[PASS] $1"
    PASS=$((PASS + 1))
}

fail() {
    echo "[FAIL] $1"
    FAIL=$((FAIL + 1))
}

echo "=================================================================="
echo " QNX Sensor Aggregator - Automated Target Verification"
echo " Binary directory: ${BIN_DIR}"
echo "=================================================================="

# Unit test binaries (verify sensor gen, protocol, processor, thread pool, mutex/condvar)
if "${BIN_DIR}/test_protocol"; then
    pass "Unit tests: test_protocol (headers, bounds, CRC32, rejection)"
else
    fail "Unit tests: test_protocol"
fi

if "${BIN_DIR}/test_sensor"; then
    pass "Unit tests: test_sensor (64KB payload, deterministic PRNG, anomalies)"
else
    fail "Unit tests: test_sensor"
fi

if "${BIN_DIR}/test_processor"; then
    pass "Unit tests: test_processor (4 workers, avg/min/max/MA/anomalies, mutex/condvar)"
else
    fail "Unit tests: test_processor"
fi

# TEST 3 & TEST 4: Unavailable server + 10-second connection timeout
echo ""
echo "--- Running TEST 3 & TEST 4: Unavailable server & 10s timeout ---"
START_T=$(date +%s)
if "${BIN_DIR}/sensor_client" -S sensor_aggregator_absent -t 10 >/tmp/test_timeout.log 2>&1; then
    fail "TEST 3/4: Client unexpectedly succeeded when server unavailable"
else
    END_T=$(date +%s)
    ELAPSED=$((END_T - START_T))
    echo "Timeout test output:"
    cat /tmp/test_timeout.log
    if [ "${ELAPSED}" -ge 9 ]; then
        pass "TEST 3 & TEST 4: Client rejected unavailable server and timed out after ${ELAPSED}s"
    else
        fail "TEST 3 & TEST 4: Timeout elapsed (${ELAPSED}s) < 9s"
    fi
fi

# TEST 1: Start server
echo ""
echo "--- Starting sensor_server in background ---"
"${BIN_DIR}/sensor_server" -v >/tmp/test_server.log 2>&1 &
SRV_PID=$!
sleep 1

if kill -0 "${SRV_PID}" 2>/dev/null; then
    pass "TEST 1: sensor_server started (PID=${SRV_PID})"
else
    fail "TEST 1: sensor_server failed to stay running"
    cat /tmp/test_server.log
    exit 1
fi

# TEST 6: Invalid message type rejection
echo ""
echo "--- Running TEST 6: Invalid message type rejection ---"
if "${BIN_DIR}/sensor_client" --test-invalid-msg -v; then
    pass "TEST 6: Invalid message type rejected cleanly by server"
else
    fail "TEST 6: Invalid message type test failed"
fi

# Undersized payload rejection (< 64 KB)
echo ""
echo "--- Running Undersized payload (< 64 KB) rejection ---"
if "${BIN_DIR}/sensor_client" --test-small-payload -v; then
    pass "Payload validation: Undersized payload (< 64 KB) rejected cleanly"
else
    fail "Payload validation: Undersized payload test failed"
fi

# TEST 2, 5, 7-16, 17: Full end-to-end 64KB + 4 workers + async pulse + repeated requests
echo ""
echo "--- Running TEST 2, 5, 7-17: 5 repeated 64KB requests ---"
if "${BIN_DIR}/sensor_client" -r 5 -s 42 -w 8 -v; then
    pass "TEST 2, 5, 7-17: 64KB IOV transfer, 4 workers, async pulse, repeated requests"
else
    fail "TEST 2, 5, 7-17: End-to-end client run failed"
fi

# TEST 18: Graceful server shutdown
echo ""
echo "--- Running TEST 18: Graceful remote shutdown & cleanup ---"
if "${BIN_DIR}/sensor_client" --shutdown-server; then
    wait "${SRV_PID}"
    SRV_EXIT=$?
    if [ "${SRV_EXIT}" -eq 0 ]; then
        pass "TEST 18: Server shut down and cleaned up resources cleanly"
    else
        fail "TEST 18: Server exited with status ${SRV_EXIT}"
    fi
else
    fail "TEST 18: Failed to send shutdown command"
    kill "${SRV_PID}" 2>/dev/null
    wait "${SRV_PID}" 2>/dev/null
fi

echo ""
echo "--- Server Log ---"
cat /tmp/test_server.log
rm -f /tmp/test_timeout.log /tmp/test_server.log

echo "=================================================================="
echo " QNX Target Verification Summary: PASS=${PASS}, FAIL=${FAIL}"
echo "=================================================================="
[ "${FAIL}" -eq 0 ]
