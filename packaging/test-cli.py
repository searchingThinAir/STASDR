#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
"""Check sta-cli's live views and menu without a module: the views read a generated recording.

    test-cli.py <sta-cli> [--libdir DIR]

--libdir adds DIR to the library search path of sta-cli (for a package that is not installed).
Prints plain ASCII so it works in any console encoding.
"""
import math
import os
import re
import struct
import subprocess
import sys
import tempfile

args = sys.argv[1:]
if not args:
    sys.exit(__doc__)
cli = args[0]
env = dict(os.environ, COLUMNS="100", LINES="30", STA_NO_UPDATE_CHECK="1")  # no network in these tests
env.pop("NO_COLOR", None)
if "--libdir" in args:
    libdir = args[args.index("--libdir") + 1]
    for var in ("DYLD_LIBRARY_PATH", "LD_LIBRARY_PATH"):
        env[var] = libdir + os.pathsep + env.get(var, "")


def fail(msg):
    print(f"FAIL sta-cli live views: {msg}")
    sys.exit(1)


def run(*argv, stdin=None, code=0):
    p = subprocess.run([cli, *argv], input=stdin, capture_output=True, text=True, encoding="utf-8",
                       errors="replace", env=env, timeout=120)
    if p.returncode != code:
        fail(f"'sta-cli {' '.join(argv)}' exited {p.returncode}: {p.stderr.strip()[-400:]}")
    return p.stdout


# A complex tone at +100 kHz, amplitude 0.1 of full scale (-20 dBFS), sampled at 1 MSPS.
rate = 1_000_000
tmp = tempfile.mkdtemp()
rec = os.path.join(tmp, "tone.sc16")
with open(rec, "wb") as f:
    buf = bytearray()
    for i in range(100_000):
        ph = 2 * math.pi * 100e3 * i / rate
        buf += struct.pack("<hh", round(204.8 * math.cos(ph)), round(204.8 * math.sin(ph)))
    f.write(buf)

out = run("fft", "-i", rec, "-r", "1M", "-f", "100M", "--frames", "1", "--ascii")
m = re.search(r"Peak 100\.100 MHz\s+(-?\d+\.\d) dBFS", out)
if not m or not -21.5 < float(m.group(1)) < -19:
    fail(f"fft did not find the -20 dBFS tone at 100.100 MHz:\n{out[-600:]}")
fft_db = float(m.group(1))

out = run("waterfall", "-i", rec, "-r", "1M", "-f", "100M", "--fps", "30", "--frames", "3", "--ascii")
lines = out.rstrip("\n").split("\n")
if len(lines) != 6 or any(len(l) != 99 for l in lines[3:]):
    fail(f"waterfall: expected a 3-line header and 3 lines of 99 columns:\n{out}")
# the tone is the brightest column, a tenth of the span right of the centre
col = max(range(99), key=lambda c: " .:-=+*#%@".index(lines[3][c]))
if abs(col - 99 * 0.6) > 2:
    fail(f"waterfall: brightest column {col}, expected about {99 * 0.6:.0f}:\n{out}")

out = run("level", "-i", rec, "-r", "1M", "--frames", "1")
m = re.search(r"RMS\s+(-?\d+\.\d) dBFS", out)
if not m or abs(float(m.group(1)) + 20) > 0.3:
    fail(f"level: expected RMS -20.0 dBFS:\n{out}")

out = run("menu", stdin="9\n\nq\n")
if "Spectrum (FFT)" not in out or "sta-cli fft" not in out or "Live spectrum" not in out:
    fail(f"menu:\n{out[-800:]}")

if "Update the SDK" not in out:
    fail(f"menu has no update entry:\n{out[-800:]}")

# the updater's options (no download here: 'sta-cli update' itself needs the network)
if "--check" not in run("help", "update"):
    fail("'sta-cli help update' does not list --check")
run("update", "--no-such-option", code=2)

print(f"OK sta-cli live views: fft (tone at {fft_db} dBFS), waterfall, level, menu, update options")
