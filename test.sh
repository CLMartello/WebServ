#!/bin/bash

EXEC="./http"

TOTAL=0
PASSED=0
FAILED=0

run_test()
{
    NAME="$1"
    REQUEST="$2"
    EXPECTED="$3"

    TOTAL=$((TOTAL + 1))

    ACTUAL=$(printf "%s" "$REQUEST" | "$EXEC")

    SIZE=$(printf "%s" "$REQUEST" | wc -c | tr -d ' ')

    echo ""
    echo "========================================"
    echo "TEST: $NAME"
    echo "SIZE: $SIZE bytes"
    echo "========================================"

    if [ "$ACTUAL" = "$EXPECTED" ]; then
        echo "PASS"
        PASSED=$((PASSED + 1))
    else
        echo "FAIL"
        FAILED=$((FAILED + 1))

        echo "--- EXPECTED ---"
        printf "%s\n" "$EXPECTED"

        echo "--- ACTUAL ---"
        printf "%s\n" "$ACTUAL"
    fi
}

VALID_GET=$'Method is: GET\nTarget is: /api/users\nVersion is: HTTP/1.1'
VALID_POST=$'Method is: POST\nTarget is: /api/users\nVersion is: HTTP/1.1'
VALID_DELETE=$'Method is: DELETE\nTarget is: /api/users/42\nVersion is: HTTP/1.1'

# ==========================================
# 1. VALID REQUEST LINES
# ==========================================

run_test "Valid GET" \
$'GET /api/users HTTP/1.1\r\n' \
"$VALID_GET"

run_test "Valid POST" \
$'POST /api/users HTTP/1.1\r\n' \
"$VALID_POST"

run_test "Valid DELETE" \
$'DELETE /api/users/42 HTTP/1.1\r\n' \
"$VALID_DELETE"

run_test "HTTP/1.1" \
$'GET /api/users HTTP/1.1\r\n' \
$'Method is: GET\nTarget is: /api/users\nVersion is: HTTP/1.1'

run_test "HTTP/1.0" \
$'GET /api/users HTTP/1.0\r\n' \
$'The error is: 505'

run_test "Root target" \
$'GET / HTTP/1.1\r\n' \
$'Method is: GET\nTarget is: /\nVersion is: HTTP/1.1'

run_test "Query string" \
$'GET /api/users?id=42 HTTP/1.1\r\n' \
$'Method is: GET\nTarget is: /api/users?id=42\nVersion is: HTTP/1.1'

run_test "Absolute URI" \
$'GET http://example.com/api/users HTTP/1.1\r\n' \
$'Method is: GET\nTarget is: http://example.com/api/users\nVersion is: HTTP/1.1'

# ==========================================
# 2. INVALID METHODS
# ==========================================

run_test "Empty method" \
$' /api/users HTTP/1.1\r\n' \
$'The error is: 400'

run_test "Invalid method character" \
$'GE@T /api/users HTTP/1.1\r\n' \
$'The error is: 400'

run_test "Method with number" \
$'GET1 /api/users HTTP/1.1\r\n' \
$'The error is: 501'

run_test "Method with whitespace" \
$'GE T /api/users HTTP/1.1\r\n' \
$'The error is: 400'

run_test "Lowercase method" \
$'get /api/users HTTP/1.1\r\n' \
$'The error is: 501'

# ==========================================
# 3. INVALID TARGETS
# ==========================================

run_test "Missing target" \
$'GET HTTP/1.1\r\n' \
$'The error is: 400'

run_test "Empty target" \
$'GET  HTTP/1.1\r\n' \
$'The error is: 400'

run_test "Target with space" \
$'GET /api users HTTP/1.1\r\n' \
$'The error is: 400'

run_test "Target with fragment" \
$'GET /api/users#section HTTP/1.1\r\n' \
$'The error is: 400'

# ==========================================
# 4. INVALID HTTP VERSIONS
# ==========================================

run_test "Missing version" \
$'GET /api/users\r\n' \
$'The error is: 400'

run_test "Invalid version" \
$'GET /api/users HTTP/9.9\r\n' \
$'505 HTTP Version Not Supported'

run_test "HTTP/2.0" \
$'GET /api/users HTTP/2.0\r\n' \
$'505 HTTP Version Not Supported'

run_test "Malformed version" \
$'GET /api/users HTTP/1\r\n' \
$'400 Bad Request'

run_test "Lowercase version" \
$'GET /api/users http/1.1\r\n' \
$'400 Bad Request'

# ==========================================
# 5. MALFORMED REQUEST LINES
# ==========================================

run_test "Empty request line" \
$'\r\n' \
$'400 Bad Request'

run_test "Only method" \
$'GET\r\n' \
$'400 Bad Request'

run_test "Only target" \
$'/api/users\r\n' \
$'400 Bad Request'

run_test "Extra element" \
$'GET /api/users HTTP/1.1 EXTRA\r\n' \
$'400 Bad Request'

run_test "Extra whitespace" \
$'GET  /api/users HTTP/1.1\r\n' \
$'400 Bad Request'

run_test "Missing CRLF" \
$'GET /api/users HTTP/1.1' \
$'400 Bad Request'

# ==========================================
# SUMMARY
# ==========================================

echo ""
echo "========================================"
echo "             TEST SUMMARY"
echo "========================================"

echo "TOTAL:  $TOTAL"
echo "PASSED: $PASSED"
echo "FAILED: $FAILED"

echo "========================================"

if [ "$FAILED" -gt 0 ]; then
    exit 1
fi

exit 0
