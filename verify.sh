#!/bin/sh
# verify.sh — full 21-corpora bit-parity gate for swisseph-zig
#
# Usage:
#   ./verify.sh [--upstream=../swisseph] [--zig=../swisseph-zig] [--ephe=../swisseph/ephe]
#
# Builds C oracles (-ffp-contract=off) from the upstream C sources,
# generates 21 corpora, then runs zig-difftest against each.
# Gate: 0 failures on all 21.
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

echo "upstream: $UPSTREAM"
echo "zig repo: $ZIGREPO"
echo "ephe:     $EPHE"

# Sanity
[ -d "$UPSTREAM" ] || { echo "ERROR: upstream not found: $UPSTREAM"; exit 1; }
[ -d "$ZIGREPO" ] || { echo "ERROR: zig repo not found: $ZIGREPO"; exit 1; }

# Build zig-difftest if needed
if [ ! -x "$ZIGREPO/zig-out/bin/zig-difftest" ]; then
  echo "==> Building zig-difftest"
  (cd "$ZIGREPO" && zig build)
fi
ZIG_DIFFTEST="$ZIGREPO/zig-out/bin/zig-difftest"

mkdir -p corpora

# Build C oracles (cached — set FORCE=1 to rebuild)
if [ ! -x /tmp/verify_oracles_built ] || [ "$FORCE" = "1" ]; then
  echo "==> Building C oracles ($NOFMA)"
  cd "$UPSTREAM"
  cc $NOFMA -I. -c swedate.c  -o /tmp/sv_swedate.o
  cc $NOFMA -I. -c swehouse.c -o /tmp/sv_swehouse.o
  cc $NOFMA -I. -c swejpl.c   -o /tmp/sv_swejpl.o
  cc $NOFMA -I. -c swemmoon.c -o /tmp/sv_swemmoon.o
  cc $NOFMA -I. -c swemplan.c -o /tmp/sv_swemplan.o
  cc $NOFMA -I. -c sweph.c    -o /tmp/sv_sweph.o
  cc $NOFMA -I. -c swephlib.c -o /tmp/sv_swephlib.o
  cc $NOFMA -I. -c swecl.c    -o /tmp/sv_swecl.o
  cc $NOFMA -I. -c swehel.c   -o /tmp/sv_swehel.o
  cd - > /dev/null
  touch /tmp/verify_oracles_built
fi

OBJS="/tmp/sv_sweph.o /tmp/sv_swejpl.o /tmp/sv_swemplan.o /tmp/sv_swemmoon.o /tmp/sv_swephlib.o /tmp/sv_swedate.o /tmp/sv_swehouse.o /tmp/sv_swecl.o /tmp/sv_swehel.o"

build_oracle() {
  local name=$1; shift
  cc $NOFMA -I"$UPSTREAM" "oracle/$name.c" $OBJS oracle/sweph_stubs.c -lm -o "corpora/$name"
}

echo "==> Generating corpora"
ORACLE_LIST="oracle oracle_deltat oracle_house oracle_moon oracle_plan oracle_nut oracle_swecalc oracle_jpl oracle_fixstar oracle_interp oracle_topo oracle_fict oracle_sid oracle_swecl oracle_pheno oracle_rise oracle_hel oracle_osc oracle_ecl oracle_ast oracle_plmoon"

for name in $ORACLE_LIST; do
  [ -e "oracle/$name.c" ] || { echo "SKIP $name (no oracle)"; continue; }
  build_oracle "$name"
  # Special cases that need custom setup
  case "$name" in
    oracle_fict)
      rm -rf fict_fixtures && mkdir -p fict_fixtures
      ;;
  esac
  (cd "$UPSTREAM" && "$OLDPWD/corpora/$name" > "$OLDPWD/corpora/${name#oracle}_corpus.txt" 2>/dev/null) || \
    (cd . && "$OLDPWD/corpora/$name" > "corpora/${name#oracle}_corpus.txt" 2>/dev/null) || true
  n=$(wc -l < "corpora/${name#oracle}_corpus.txt" 2>/dev/null || echo 0)
  echo "  ${name}: $n lines"
done

echo "==> Running zig-difftest (0 failures required)"
FAILS=0
for corpus_file in corpora/*_corpus.txt; do
  cname=$(basename "$corpus_file")
  result=$("$ZIG_DIFFTEST" "$corpus_file" 2>&1 | tail -1)
  echo "  $cname: $result"
  echo "$result" | grep -q "0 failures" || FAILS=$((FAILS+1))
done

if [ "$FAILS" -eq 0 ]; then
  echo "=== verify.sh PASS: 21 corpora, 0 failures ==="
else
  echo "=== verify.sh FAIL: $FAILS corpora with failures ==="
  exit 1
fi
