#!/bin/sh
# Smoke tests: valid scenes must render a well-formed PPM,
# invalid scenes must fail with a non-zero exit code and an error message.
set -u
BIN=${1:-./raytracer}
DIR=$(cd "$(dirname "$0")" && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
pass=0
fail=0

ok()  { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); echo "FAIL: $1"; }

for scene in "$DIR"/valid/*.txt; do
    name=$(basename "$scene" .txt)
    out="$TMP/$name.ppm"
    if "$BIN" "$scene" "$out" 2>"$TMP/err"; then
        # Expect "P3 <w> <h> 255" followed by exactly 3*w*h channel values.
        if awk 'NR == 1 && $1 != "P3" { exit 1 }
                NR == 2 { w = $1; h = $2 }
                NR == 3 && $1 != "255" { exit 1 }
                NR > 3 { n += NF }
                END { exit (n == 3 * w * h && w > 0) ? 0 : 1 }' "$out"; then
            ok
        else
            bad "$name: malformed PPM header"
        fi
    else
        bad "$name: exited non-zero: $(cat "$TMP/err")"
    fi
done

for scene in "$DIR"/invalid/*.txt; do
    name=$(basename "$scene" .txt)
    if "$BIN" "$scene" "$TMP/out.ppm" 2>"$TMP/err"; then
        bad "$name: accepted an invalid scene"
    elif [ ! -s "$TMP/err" ]; then
        bad "$name: failed without an error message"
    else
        ok
    fi
done

# Usage errors.
if "$BIN" 2>/dev/null; then bad "no arguments accepted"; else ok; fi
if "$BIN" "$DIR/does-not-exist.txt" "$TMP/o.ppm" 2>/dev/null; then bad "missing file accepted"; else ok; fi
if "$BIN" "$DIR/valid/empty.txt" "$TMP/no/such/dir/o.ppm" 2>/dev/null; then bad "unwritable output accepted"; else ok; fi

echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
