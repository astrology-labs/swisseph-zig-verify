#!/bin/sh
# abi-verify.sh — 107-symbol C-ABI parity gate
# Usage: ./abi-verify.sh [--zig=../swisseph-zig] [--upstream=../swisseph]
set -e
cd "$(dirname "$0")"
UPSTREAM="../swisseph"
ZIGREPO="../swisseph-zig"
for arg in "$@"; do
  case "$arg" in
    --upstream=*) UPSTREAM="${arg#--upstream=}" ;;
    --zig=*) ZIGREPO="${arg#--zig=}" ;;
  esac
done

echo "=== Symbol count check ==="
ZIG_LIB="$ZIGREPO/zig-out/lib/libswe.dylib"
[ -e "$ZIG_LIB" ] || ZIG_LIB="$ZIGREPO/zig-out/lib/libswe.so"
if [ ! -e "$ZIG_LIB" ]; then
  echo "Building libswe..."
  (cd "$ZIGREPO" && zig build libswe)
  ZIG_LIB="$ZIGREPO/zig-out/lib/libswe.dylib"
  [ -e "$ZIG_LIB" ] || ZIG_LIB="$ZIGREPO/zig-out/lib/libswe.so"
fi

ZIG_SYM=$(nm "$ZIG_LIB" | grep " T _swe" | wc -l)
echo "Zig lib: $ZIG_SYM swe_* symbols (incl shims)"
if [ "$ZIG_SYM" -lt 107 ]; then echo "FAIL: missing symbols ($ZIG_SYM < 107)"; exit 1; fi
echo "Symbol check OK"

echo "=== Pure helper parity ==="
cat > /tmp/abi_compare_verify.c << 'C'
#include "swephexp.h"
#include <stdio.h>
#include <string.h>
int main(){
    printf("csnorm %d %d\n", swe_csnorm(0), swe_csnorm(-1));
    printf("difcsn %d\n", swe_difcsn(1000,2000));
    printf("difcs2n %d %d\n", swe_difcs2n(1000,2000), swe_difcs2n(200000,100));
    printf("csroundsec %d %d\n", swe_csroundsec(12345), swe_csroundsec(129599900));
    printf("d2l %.1f %d %.1f %d\n", 3.7, swe_d2l(3.7), -2.3, swe_d2l(-2.3));
    printf("dow %.1f %d\n", 2451545.0, swe_day_of_week(2451545.0));
    char a[64];
    swe_cs2timestr(123456, ':', 0, a); printf("timestr %s\n", a);
    swe_cs2lonlatstr(123456, 'E','W', a); printf("lonlat %s\n", a);
    swe_cs2degstr(123456, a); printf("degstr %s\n", a);
    printf("deltat %.9f\n", swe_deltat(2451545.0));
    swe_set_tid_acc(-25.5); printf("tid %.2f\n", swe_get_tid_acc());
    char s[256]; swe_version(s); printf("ver %s\n", s);
    return 0;
}
C
cd "$UPSTREAM"
if [ ! -e libswe.a ]; then make libswe.a 2>/dev/null || true; fi
cc -I. /tmp/abi_compare_verify.c libswe.a -lm -o /tmp/abi_c 2>&1
cd - > /dev/null
cc -I"$UPSTREAM/include" -I"$UPSTREAM" /tmp/abi_compare_verify.c "$ZIG_LIB" -L"$ZIGREPO/zig-out/lib" -Wl,-rpath,"$ZIGREPO/zig-out/lib" -lm -o /tmp/abi_z 2>&1
/tmp/abi_c > /tmp/abi_c_out.txt
/tmp/abi_z > /tmp/abi_z_out.txt
if diff -u /tmp/abi_c_out.txt /tmp/abi_z_out.txt; then
  echo "Pure helper parity OK"
else
  echo "FAIL: pure helper diff"
  exit 1
fi
echo "=== abi-verify.sh PASS ==="
