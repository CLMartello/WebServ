#!/bin/bash

test_case() {
    request="$1"
    expected="$2"

    result=$(printf "%b" "$request" | ./http 2>&1)

    if echo "$result" | grep -Fxq "The error is: $expected"; then
        echo "PASS"
    else
        echo "FAIL (expected: The error is: $expected)"
        echo "$result" | cat -e
    fi
}

test_case 'GETT /api/users HTTP/1.1\r\nAAA, 31' 501
test_case 'GeT /api/users HTTP/1.1\r\nAAA, 30' 501
test_case 'GET /api/users HTTP/9.9\r\nAAA, 30' 505
test_case 'GET /api/users HTTP/1.a\r\nAAA, 30' 400
