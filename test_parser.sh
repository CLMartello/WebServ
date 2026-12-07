#!/bin/bash

GREEN='\033[0;32m'
RED='\033[0;31m'
CYAN='\033[0;36m'
NC='\033[0m'

run_test()
{
    local number="$1"
    local description="$2"
    local expected="$3"
    local request="$4"

    printf "%b" "$request" > request.txt

    echo ""
    echo "============================================================"
    echo -e "${CYAN}TEST $number: $description${NC}"
    echo -e "Expected: ${GREEN}$expected${NC}"
    echo "============================================================"

    ./http < /dev/null

    echo ""
    echo "==================== END TEST $number ===================="
    echo ""
}

# ============================================================
# 1. BASIC REQUESTS
# ============================================================

run_test 1 "Simple GET" "OK" \
'GET / HTTP/1.1\r\nHost: localhost\r\n\r\n'

run_test 2 "GET with query string" "OK" \
'GET /index.html?name=test&id=123 HTTP/1.1\r\nHost: localhost\r\n\r\n'

run_test 3 "POST with fixed body" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Type: text/plain\r\nContent-Length: 5\r\nConnection: keep-alive\r\n\r\nhello'

run_test 4 "DELETE request" "OK" \
'DELETE /files/test.txt HTTP/1.1\r\nHost: localhost\r\n\r\n'

run_test 5 "POST with empty body" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Length: 0\r\n\r\n'

# ============================================================
# 2. REQUEST LINE ERRORS
# ============================================================

run_test 6 "Missing HTTP version" "400" \
'GET /index.html\r\nHost: localhost\r\n\r\n'

run_test 7 "Missing target" "400" \
'GET  HTTP/1.1\r\nHost: localhost\r\n\r\n'

run_test 8 "Invalid HTTP version" "505" \
'GET / HTTP/2.0\r\nHost: localhost\r\n\r\n'

run_test 9 "Unsupported method GET" "501" \
'GET /upload HTTP/1.1\r\nHost: localhost\r\n\r\n'

run_test 10 "Invalid request line" "400" \
'INVALID\r\nHost: localhost\r\n\r\n'

# ============================================================
# 3. HEADER TESTS
# ============================================================

run_test 11 "Multiple headers" "OK" \
'GET / HTTP/1.1\r\nHost: localhost\r\nUser-Agent: webserv-test\r\nAccept: */*\r\nConnection: close\r\n\r\n'

run_test 12 "Header without colon" "400" \
'GET / HTTP/1.1\r\nHost: localhost\r\nInvalidHeader\r\n\r\n'

run_test 13 "Header name with space" "400" \
'GET / HTTP/1.1\r\nHost: localhost\r\nInvalid Header: test\r\n\r\n'

run_test 14 "Empty header name" "400" \
'GET / HTTP/1.1\r\nHost: localhost\r\n: test\r\n\r\n'

run_test 15 "Empty header value" "OK" \
'GET / HTTP/1.1\r\nHost: localhost\r\nX-Custom:\r\n\r\n'

run_test 16 "Missing Host header" "400" \
'GET / HTTP/1.1\r\nUser-Agent: test\r\n\r\n'

run_test 17 "Duplicate Content-Length" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Length: 5\r\nContent-Length: 5\r\n\r\nhello'

# ============================================================
# 4. CONTENT-LENGTH TESTS
# ============================================================

run_test 18 "Normal fixed body" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Length: 5\r\n\r\nhello'

run_test 19 "Content-Length zero" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Length: 0\r\n\r\n'

run_test 20 "Invalid Content-Length" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Length: abc\r\n\r\nhello'

run_test 21 "Negative Content-Length" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Length: -5\r\n\r\nhello'

run_test 22 "Content-Length overflow" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Length: 999999999999999999999999999999\r\n\r\n'

# ============================================================
# 5. CHUNKED BODY TESTS
# ============================================================

run_test 23 "Simple chunk" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\n\r\n'

run_test 24 "Multiple chunks" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n6\r\n world\r\n0\r\n\r\n'

run_test 25 "Hexadecimal chunk size A" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\nA\r\n0123456789\r\n0\r\n\r\n'

run_test 26 "Empty chunked body" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n'

run_test 27 "Chunk with CRLF inside body" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n8\r\nhelloo\r\n\r\n0\r\n\r\n'

run_test 28 "Chunk extension" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5;name=value\r\nhello\r\n0\r\n\r\n'

# ============================================================
# 6. INVALID CHUNK SIZES
# ============================================================

run_test 29 "Invalid hexadecimal G" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\nG\r\nhello\r\n0\r\n\r\n'

run_test 30 "Negative chunk size" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n-5\r\nhello\r\n0\r\n\r\n'

run_test 31 "Invalid hexadecimal characters" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n12XYZ\r\nhello\r\n0\r\n\r\n'

run_test 32 "Chunk size overflow" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\nFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF\r\nhello\r\n0\r\n\r\n'

run_test 33 "Empty chunk size" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n\r\nhello\r\n0\r\n\r\n'

# ============================================================
# 7. INVALID CHUNK DELIMITERS
# ============================================================

run_test 34 "Invalid CRLF after chunk data" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhelloXX0\r\n\r\n'

run_test 35 "LF instead of CRLF" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\n0\r\n\r\n'

# ============================================================
# 8. TRAILERS
# ============================================================

run_test 36 "One valid trailer" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\nX-Checksum: abc123\r\n\r\n'

run_test 37 "Multiple valid trailers" "OK" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\nX-Checksum: abc123\r\nX-Custom: test\r\n\r\n'

run_test 38 "Invalid trailer without colon" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\nInvalidHeaderWithoutColon\r\n\r\n'

run_test 39 "Invalid trailer field name" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\nInvalid Header: test\r\n\r\n'

run_test 40 "Forbidden Content-Length trailer" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\nContent-Length: 5\r\n\r\n'

# ============================================================
# 9. TRANSFER ENCODING
# ============================================================

run_test 41 "Content-Length and Transfer-Encoding together" "400" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Length: 5\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\n\r\n'

run_test 42 "Unsupported Transfer-Encoding" "501" \
'POST /upload HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: compress\r\n\r\n'

# ============================================================
# 10. CONNECTION
# ============================================================

run_test 43 "Connection close" "OK" \
'GET / HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n'

run_test 44 "Connection keep-alive" "OK" \
'GET / HTTP/1.1\r\nHost: localhost\r\nConnection: keep-alive\r\n\r\n'

run_test 45 "Connection close with keep-alive" "OK, close connection" \
'GET / HTTP/1.1\r\nHost: localhost\r\nConnection: close, keep-alive\r\n\r\n'

echo ""
echo "============================================================"
echo "                 ALL TESTS COMPLETED"
echo "============================================================"
