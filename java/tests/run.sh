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
diag=[json.loads(line.removeprefix("JAVA_DIAGNOSTICS ")) for line in open(sys.argv[1]) if line.startswith("JAVA_DIAGNOSTICS ")]
assert len(diag)==1 and diag[0]["event"]=="reader_done"
assert diag[0]["requested_speed"]==8 and diag[0]["speed_changes"]==2
assert diag[0]["transport_faults"]==6 and diag[0]["block_sectors"]==27
assert diag[0]["speed_control_disabled"]==1
assert diag[0]["read_us"]==diag[0]["timed_reads"]==0

print("JSON progress and diagnostics: passed")
PY
./cdparanoia -V 2>&1 | grep -F '10.2-java.0.3'
./cdparanoia --help | grep -F -- '--java-progress'
./cdparanoia --help | grep -F -- '--java-adaptive'
./cdparanoia --help | grep -F -- '--java-diagnostics'
for bad in 0 28 invalid; do
  if ./cdparanoia --java-block-sectors "$bad" -V >/dev/null 2>&1; then
    echo "Invalid block cap accepted: $bad" >&2; exit 1
  fi
done
# No real optical drive is accessed in this test.
if ./cdparanoia -d "$tmp/does-not-exist" -Q >"$tmp/query" 2>&1; then
  echo "ERROR: missing-drive query unexpectedly succeeded" >&2; exit 1
fi
echo "Missing-device query: correctly returned nonzero"
