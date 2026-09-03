#!/bin/sh
# Oracle build for swehel: the original swehel.c reads its function-local
# `serr` buffer UNINITIALIZED in swe_heliacal_ut() when the moon path
# succeeds (C UB: leftover stack bytes from a previous call at the same
# depth leak into serr_ret). The port zero-initializes the buffer; the
# deterministic (canonical) semantics is the zeroed one. This patch makes
# the oracle deterministic by clearing the local buffer; it changes NO
# arithmetic and no control flow.
sed '3403a\
  *serr = '"'"'\\0'"'"'; /* ORACLE-ONLY determinism patch: clear the otherwise-uninitialized local serr (see make_oracle_swehel.sh) */
' ../swehel.c > swehel_oracle_patched.c
