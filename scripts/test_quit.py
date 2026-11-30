"""Run after make: python scripts/test_quit.py (Python standard library only)."""

import os
from pathlib import Path
import subprocess


root = Path(__file__).resolve().parent.parent
program = root / ("inventory.exe" if os.name == "nt" else "inventory")
cases = [
    ("LF", b"QUIT\n", b"BYE\n"),
    ("CRLF", b"QUIT\r\n", b"BYE\n"),
    ("no final newline", b"QUIT", b"BYE\n"),
    ("stop after QUIT", b"QUIT\nQUIT\n", b"BYE\n"),
    ("empty EOF", b"", b""),
]

for name, input_bytes, expected in cases:
    result = subprocess.run(
        [str(program)], input=input_bytes, capture_output=True, cwd=root, timeout=5
    )
    actual = result.stdout.replace(b"\r\n", b"\n")
    if result.returncode != 0 or actual != expected or result.stderr:
        raise SystemExit(
            f"FAIL {name}: returncode={result.returncode}, "
            f"stdout={result.stdout!r}, stderr={result.stderr!r}"
        )
    print(f"PASS {name}")

print(f"Result: {len(cases)} of {len(cases)} smoke tests passed.")
