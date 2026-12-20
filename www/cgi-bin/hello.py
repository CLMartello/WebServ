#!/usr/bin/env python3
import os, sys

print("Content-type: text/plain")
print()
n = int(os.environ.get("CONTENT_LENGTH", "0"))
print("got:", sys.stdin.read(n))