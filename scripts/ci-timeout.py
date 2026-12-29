#!/usr/bin/env python3
"""Run a CI subprocess with a hard timeout and tear down its child process group."""
import os
import signal
import subprocess
import sys

seconds = float(sys.argv[1])
command = sys.argv[2:]
print(f"CI deadline: {seconds:g}s for {command[0]}", flush=True)
process = subprocess.Popen(command, start_new_session=True)
try:
    code = process.wait(timeout=seconds)
except subprocess.TimeoutExpired:
    print(f"CI timeout after {seconds:g}s: {command[0]}", file=sys.stderr, flush=True)
    try:
        os.killpg(process.pid, signal.SIGTERM)
        process.wait(timeout=3)
    except subprocess.TimeoutExpired:
        os.killpg(process.pid, signal.SIGKILL)
        process.wait()
    except ProcessLookupError:
        pass
    code = 124
sys.exit(code if code >= 0 else 128 - code)
