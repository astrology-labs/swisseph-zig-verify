#!/bin/sh
# tools_verify.sh — CLI tools byte-exact gate
# Usage: ./tools_verify.sh [--zig=../swisseph-zig] [--upstream=../swisseph] [--ephe=...]
set -e
cd "$(dirname "$0")"
UPSTREAM="../swisseph"
ZIGREPO="../swisseph-zig"
EPHE=""
for arg in "$@"; do
  case "$arg" in
    --upstream=*) UPSTREAM="${arg#--upstream=}" ;;
    --zig=*) ZIGREPO="${arg#--zig=}" ;;
    --ephe=*) EPHE="${arg#--ephe=}" ;;
  esac
done
EPHE="${EPHE:-$UPSTREAM/ephe}"
NOFMA="-g -O0 -ffp-contract=off"
SWETEST_BIN="$ZIGREPO/zig-out/bin/swetest"

if [ ! -x "$SWETEST_BIN" ]; then
  echo "Building zig tools..."
  (cd "$ZIGREPO" && zig build)
fi

if [ ! -x /tmp/tv_swetest_nofma ] || [ "$FORCE" = "1" ]; then
  echo "Building C tool oracles ($NOFMA)"
  cd "$UPSTREAM"
  cc $NOFMA -I. swetest.c swedate.c swehouse.c swejpl.c swemmoon.c swemplan.c sweph.c swephlib.c swecl.c swehel.c -lm -o /tmp/tv_swetest_nofma
  cc $NOFMA -I. obama.c swedate.c swehouse.c swejpl.c swemmoon.c swemplan.c sweph.c swephlib.c swecl.c swehel.c -lm -o /tmp/tv_obama_nofma
  cc $NOFMA -I. swemini.c swedate.c swehouse.c swejpl.c swemmoon.c swemplan.c sweph.c swephlib.c swecl.c swehel.c -lm -o /tmp/tv_swemini_nofma
  cc $NOFMA -I. swevents.c swedate.c swehouse.c swejpl.c swemmoon.c swemplan.c sweph.c swephlib.c swecl.c swehel.c -lm -o /tmp/tv_swevents_nofma
  cd - > /dev/null
fi

# swemini
/tmp/tv_swemini_nofma < swemini_input.txt > /tmp/tv_c_mini.txt 2>&1
"$SWETEST_BIN" < /dev/null 2>/dev/null || true
"$ZIGREPO/zig-out/bin/swemini" < swemini_input.txt > /tmp/tv_z_mini.txt 2>&1
grep -v "SwissEph file" /tmp/tv_c_mini.txt > /tmp/tv_c_mini_f.txt
grep -v "SwissEph file" /tmp/tv_z_mini.txt > /tmp/tv_z_mini_f.txt
if diff -u /tmp/tv_c_mini_f.txt /tmp/tv_z_mini_f.txt > /tmp/tv_mini_diff.txt; then
  echo "swemini OK ($(wc -l < /tmp/tv_c_mini_f.txt) lines)"
else
  echo "FAIL swemini:"; head -20 /tmp/tv_mini_diff.txt; exit 1
fi

# obama
/tmp/tv_obama_nofma > /tmp/tv_c_obama.txt 2>&1
"$ZIGREPO/zig-out/bin/obama" > /tmp/tv_z_obama.txt 2>&1
if diff -u /tmp/tv_c_obama.txt /tmp/tv_z_obama.txt > /tmp/tv_obama_diff.txt; then
  echo "obama OK ($(wc -l < /tmp/tv_c_obama.txt) lines)"
else
  echo "FAIL obama:"; head -20 /tmp/tv_obama_diff.txt; exit 1
fi

# swetest — 49 combos
n=0; fails=0
while IFS= read -r args; do
  [ -z "$args" ] && continue
  n=$((n+1))
  /tmp/tv_swetest_nofma $args > /tmp/tv_c_t.txt 2>&1
  "$SWETEST_BIN" $args > /tmp/tv_z_t.txt 2>&1
  tail -n +2 /tmp/tv_c_t.txt > /tmp/tv_c_t2.txt; tail -n +2 /tmp/tv_z_t.txt > /tmp/tv_z_t2.txt
  if ! diff -q /tmp/tv_c_t2.txt /tmp/tv_z_t2.txt > /dev/null; then
    fails=$((fails+1)); echo "FAIL swetest [$args]"; diff -u /tmp/tv_c_t2.txt /tmp/tv_z_t2.txt | head -10
  fi
done < tools_corpus.txt
echo "swetest: $n combos, $fails failures"
[ "$fails" -eq 0 ] || exit 1

# swevents
/tmp/tv_swevents_nofma -b1.1.2000 -p1 -n10 -eswe -doingr > /tmp/tv_c_ev.txt 2>&1
"$ZIGREPO/zig-out/bin/swevents" -b1.1.2000 -p1 -n10 -eswe -doingr > /tmp/tv_z_ev.txt 2>&1
tail -n +5 /tmp/tv_c_ev.txt > /tmp/tv_c_ev2.txt; tail -n +5 /tmp/tv_z_ev.txt > /tmp/tv_z_ev2.txt
if diff -u /tmp/tv_c_ev2.txt /tmp/tv_z_ev2.txt > /tmp/tv_ev_diff.txt; then
  echo "swevents OK ($(wc -l < /tmp/tv_c_ev2.txt) lines)"
else
  echo "FAIL swevents:"; head -20 /tmp/tv_ev_diff.txt; exit 1
fi

echo "=== tools_verify.sh PASS ==="
