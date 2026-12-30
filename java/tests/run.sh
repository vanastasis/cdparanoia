#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cc=${CC:-cc}
# Dead-section elimination keeps these tests independent of real hardware.
"$cc" -O2 -fsigned-char -ffunction-sections -fdata-sections \
    -Wl,--gc-sections java/tests/test_sgio.c -o "$tmp/test_sgio"
"$tmp/test_sgio"
"$cc" -O2 -fsigned-char -ffunction-sections -fdata-sections \
    -Wl,--gc-sections java/tests/test_cli.c buffering_write.c report.c \
    -o "$tmp/test_cli"
"$tmp/test_cli" 2>"$tmp/progress"
cat "$tmp/progress"
# Check JSON structure, exact and bounded progress, and no false success.
python3 - "$tmp/progress" <<'PY'
import json, sys
events = [json.loads(line.removeprefix("JAVA_PROGRESS ")) for line in
          open(sys.argv[1]) if line.startswith("JAVA_PROGRESS ")]
assert [e["event"] for e in events] == ["track_start", "track_done"], events
assert events[0]["sectors_done"] == 0
assert events[1]["sectors_done"] == events[1]["sectors_total"] == 100
assert events[1]["disc_sectors_done"] == 100
assert events[1]["disc_sectors_total"] == 200
print("JSON progress: passed")
PY
./cdparanoia -V 2>&1 | grep -F '10.2-java.0.1'
./cdparanoia --help | grep -F -- '--java-progress'
# No real optical drive is accessed in this test.
if ./cdparanoia -d "$tmp/does-not-exist" -Q >"$tmp/query" 2>&1; then
  echo "ERROR: missing-drive query unexpectedly succeeded" >&2; exit 1
fi
echo "Missing-device query: correctly returned nonzero"
