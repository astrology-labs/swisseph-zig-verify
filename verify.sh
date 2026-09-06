#!/bin/sh
# verify.sh — full 21-corpora bit-parity gate for swisseph-zig
#
# Usage:
#   ./verify.sh [--upstream=../swisseph] [--zig=../swisseph-zig] [--ephe=../swisseph/ephe]
#
# Builds C oracles (-ffp-contract=off) from the upstream C sources,
# generates 22 corpora, then runs zig-difftest against each.
# Gate: 0 failures on all 22.
#
# Ephe-path note: the C oracles hardcode swe_set_ephe_path("../ephe") and
# the JPL corpus lines embed "../ephe/*.eph" (both relative to the CWD the
# oracles/zig-difftest run in). This script runs everything from THIS repo
# root and ensures ../ephe resolves to $EPHE (symlink created if absent).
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
[ -d "$EPHE" ] || { echo "ERROR: ephe dir not found: $EPHE"; exit 1; }
[ -f "$EPHE/sefstars.txt" ] || echo "WARNING: $EPHE/sefstars.txt missing (fixstar corpus will fail)"

# ../ephe (relative to this repo root) must point at the ephe data
if [ ! -e ../ephe ]; then
  ln -s "$(cd "$EPHE" && pwd)" ../ephe
  echo "==> created ../ephe -> $EPHE"
fi

# Build zig-difftest if needed
if [ ! -x "$ZIGREPO/zig-out/bin/zig-difftest" ]; then
  echo "==> Building zig-difftest"
  (cd "$ZIGREPO" && zig build)
fi
ZIG_DIFFTEST="$ZIGREPO/zig-out/bin/zig-difftest"

mkdir -p corpora
CC="cc $NOFMA -I$UPSTREAM"

echo "==> Building C oracles ($NOFMA)"
# --- swedate (julday/revjul/date_conversion/utc_time_zone) ---
$CC -c "$UPSTREAM/swedate.c" -o corpora/swedate.o
$CC oracle/oracle.c corpora/swedate.o -lm -o corpora/oracle
./corpora/oracle > corpora/oracle_output.txt

# --- deltat (swe_deltat_ex across the full table + analytic ranges) ---
$CC -c "$UPSTREAM/swephlib.c" -o corpora/swephlib.o
$CC oracle/oracle_deltat.c corpora/swephlib.o corpora/swedate.o -lm -o corpora/oracle_deltat
./corpora/oracle_deltat > corpora/oracle_deltat_output.txt

# --- houses (swe_houses_armc_ex2 / swe_house_pos / swe_cotrans / swe_house_name) ---
# oracle_house.c stubs only untested higher-layer symbols; the tested paths use
# real code from swehouse.c + swephlib.c. serr messages containing '\n' are
# escaped as literal \n so every corpus case stays on one line.
$CC -c "$UPSTREAM/swehouse.c" -o corpora/swehouse.o
$CC oracle/oracle_house.c corpora/swehouse.o corpora/swephlib.o -lm -o corpora/oracle_house
./corpora/oracle_house > corpora/house_corpus_esc.txt

# --- Moshier moon (swemmoon + Moshier tables) ---
$CC -c "$UPSTREAM/swemmoon.c" -o corpora/swemmoon.o
$CC oracle/oracle_moon.c corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o -lm -o corpora/oracle_moon
./corpora/oracle_moon > corpora/moon_corpus.txt

# --- Moshier planets (swemplan planets 0..9; earth via EMB embofs) ---
$CC -c "$UPSTREAM/swemplan.c" -o corpora/swemplan.o
$CC oracle/oracle_plan.c corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o -lm -o corpora/oracle_plan
./corpora/oracle_plan > corpora/plan_corpus.txt

# --- nutation (swephlib nutation + lovdell terms, swi_nutation file path) ---
$CC oracle/oracle_nut.c corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o -lm -o corpora/oracle_nut
./corpora/oracle_nut > corpora/nut_corpus.txt

# --- sweph.o / swejpl.o: needed by every file-based oracle below ---
$CC -c "$UPSTREAM/sweph.c" -o corpora/sweph.o
$CC -c "$UPSTREAM/swejpl.c" -o corpora/swejpl.o

# --- swe_calc (Moshier pipeline: sun/moon/planets/nodes, apparent positions) ---
# oracle_swecalc.c links the REAL sweph.c + swejpl.c (JPL paths never taken:
# no jpl file set). sefict/eop file paths deferred, see plan.
$CC oracle/oracle_swecalc.c corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o oracle/sweph_stubs.c -lm -o corpora/oracle_swecalc
./corpora/oracle_swecalc > corpora/swecalc_corpus.txt

# --- JPL ephemeris file machinery (swejpl + SEFLG_JPLEPH + EOP) ---
$CC oracle/oracle_jpl.c corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_jpl
./corpora/oracle_jpl > corpora/jpl_corpus.txt

# --- JPLHOR nutation with LOADED EOP tables (dpsi/deps applicator) ---
# Companion to the nutation corpus, which excludes SEFLG_JPLHOR. Preloads
# real EOP via swe_set_jpl_file (de406/de441 + eop_*.txt under ../ephe);
# fails loudly when unavailable so coverage can never silently vanish.
$CC oracle/oracle_nut_eop.c corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_nut_eop
./corpora/oracle_nut_eop > corpora/nut_eop_corpus.txt

# --- fixstar (sefstars.txt load + swe_fixstar2* + magnitudes) ---
$CC oracle/oracle_fixstar.c corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_fixstar
./corpora/oracle_fixstar > corpora/fixstar_corpus.txt

# --- SWIEPH interpolation (sepl/semo file loads + swi_pladata caching) ---
$CC oracle/oracle_interp.c corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_interp
./corpora/oracle_interp > corpora/interp_corpus.txt

# --- topocentric (swe_set_topo + topocentric app pos etc.) ---
$CC oracle/oracle_topo.c corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_topo
./corpora/oracle_topo > corpora/topo_corpus.txt

# --- fictitious planets (seorbel.txt machinery + swe_calc ipl 40..69) ---
# oracle_fict.c #includes swemplan.c (static read_elements_file) and must
# NOT link swemplan.o; writes test fixtures into fict_fixtures/.
# The "#include ../swemplan.c" is rewritten to the upstream copy (this
# repo's layout differs from the main repo's) at build time.
sed "s|#include \"../swemplan.c\"|#include \"$UPSTREAM/swemplan.c\"|" oracle/oracle_fict.c > corpora/oracle_fict_patched.c
$CC corpora/oracle_fict_patched.c corpora/sweph.o corpora/swejpl.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o oracle/sweph_stubs.c -lm -o corpora/oracle_fict
rm -rf fict_fixtures && mkdir -p fict_fixtures
./corpora/oracle_fict > corpora/fict_corpus.txt

# --- sidereal (ayanamshas + SEFLG_SIDEREAL; star-based modes deferred) ---
# oracle_sid.c links the REAL sweph.c; swi_armc_to_mc is never called
# (GALCENT_MULA_WILHELM needs fixstars and is excluded from the corpus)
$CC oracle/oracle_sid.c corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_sid
./corpora/oracle_sid > corpora/sid_corpus.txt

# --- swecl primitives (refrac family + horizon transforms) ---
# oracle_swecl.c links the REAL swecl.c from upstream
$CC "$UPSTREAM/swecl.c" -c -o corpora/swecl.o
$CC oracle/oracle_swecl.c corpora/swecl.o corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_swecl
./corpora/oracle_swecl > corpora/swecl_corpus.txt

# --- pheno (swe_pheno_ut planetary phenology incl. magnitudes) ---
$CC oracle/oracle_pheno.c corpora/swecl.o corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_pheno
./corpora/oracle_pheno > corpora/pheno_corpus.txt

# --- rise/set/twilight (swe_rise_trans family) ---
$CC oracle/oracle_rise.c corpora/swecl.o corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_rise
./corpora/oracle_rise > corpora/rise_corpus.txt

# --- swehel (heliacal events): swehel_oracle_patched.c is generated from
#     upstream swehel.c — it clears an otherwise-uninitialized local serr
#     (C UB) after line 3403 so the oracle is deterministic. Changes NO
#     arithmetic; see make_oracle_swehel.sh in the main repo.
head -n 3403 "$UPSTREAM/swehel.c" > corpora/swehel_oracle_patched.c
printf "  *serr = '\\\\0'; /* ORACLE-ONLY determinism patch: clear the otherwise-uninitialized local serr (see make_oracle_swehel.sh) */\n" >> corpora/swehel_oracle_patched.c
tail -n +3404 "$UPSTREAM/swehel.c" >> corpora/swehel_oracle_patched.c
$CC -c corpora/swehel_oracle_patched.c -o corpora/swehel_oracle_patched.o
$CC oracle/oracle_hel.c corpora/swehel_oracle_patched.o corpora/swecl.o corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_hel
./corpora/oracle_hel > corpora/hel_corpus.txt

# --- nodes/apsides, orbital elements, gauquelin sector (swecl remainder) ---
# oracle_osc.c links the REAL swecl.c; kinds n1/n2/o1/o2/g1/tp
$CC oracle/oracle_osc.c corpora/swecl.o corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_osc
./corpora/oracle_osc > corpora/osc_corpus.txt

# --- eclipses & occultations (swecl: where/how/when) ---
# oracle_ecl.c links the REAL swecl.c; kinds ew/ow/eh/eg/og/el/ol/lh/lg/ll
$CC oracle/oracle_ecl.c corpora/swecl.o corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_ecl
./corpora/oracle_ecl > corpora/ecl_corpus.txt

# --- numbered asteroids (SEI_FILE_ANY_AST: ast0/ se00xxx.se1 long +
#     se00xxxs.se1 short-file retry, seasnam.txt name fallback) ---
# oracle_ast.c links the REAL sweph.c; kinds U/pn (shared with swecalc).
# Requires the ast0/ast1/ast2 sample files in ephe/ (see PORTING_PLAN.md).
$CC oracle/oracle_ast.c corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_ast
./corpora/oracle_ast > corpora/ast_corpus.txt

# --- planetary moons / SEFLG_CENTER_BODY (sepm*.se1 in ephe/sat/) ---
# oracle_plmoon.c links the REAL sweph.c; kinds U/pn/v (shared with swecalc)
$CC oracle/oracle_plmoon.c corpora/sweph.o corpora/swejpl.o corpora/swemplan.o corpora/swemmoon.o corpora/swephlib.o corpora/swedate.o corpora/swehouse.o -lm -o corpora/oracle_plmoon
./corpora/oracle_plmoon > corpora/plmoon_corpus.txt

# --- build and differential-test the Zig port ---
echo "==> Running zig-difftest (0 failures required)"
FAILS=0
for corpus_file in corpora/oracle_output.txt corpora/oracle_deltat_output.txt corpora/house_corpus_esc.txt corpora/moon_corpus.txt corpora/plan_corpus.txt corpora/nut_corpus.txt corpora/nut_eop_corpus.txt corpora/swecalc_corpus.txt corpora/sid_corpus.txt corpora/topo_corpus.txt corpora/fict_corpus.txt corpora/interp_corpus.txt corpora/jpl_corpus.txt corpora/fixstar_corpus.txt corpora/swecl_corpus.txt corpora/pheno_corpus.txt corpora/rise_corpus.txt corpora/hel_corpus.txt corpora/osc_corpus.txt corpora/ecl_corpus.txt corpora/ast_corpus.txt corpora/plmoon_corpus.txt; do
  cname=$(basename "$corpus_file")
  result=$("$ZIG_DIFFTEST" "$corpus_file" 2>&1 | tail -1)
  echo "  $cname: $result"
  echo "$result" | grep -q "0 failures" || FAILS=$((FAILS+1))
done

if [ "$FAILS" -eq 0 ]; then
  echo "=== verify.sh PASS: 22 corpora, 0 failures ==="
else
  echo "=== verify.sh FAIL: $FAILS corpora with failures ==="
  exit 1
fi
