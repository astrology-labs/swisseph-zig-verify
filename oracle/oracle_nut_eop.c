/* C oracle for JPLHOR nutation with LOADED EOP tables (dpsi/deps path).
 * Companion to oracle_nut.c, which excludes SEFLG_JPLHOR (empty tables).
 * Isolated in its own binary/corpus so the existing nut flow is untouched.
 *
 * Requires ../ephe/de406.eph (or de441.eph) + eop_1962_today.txt +
 * eop_finals.txt under the CWD convention shared with the other oracles
 * (verify repo root). Fails loudly when no suitable JPL file opens: a
 * silent empty corpus would mask missing coverage. Corpora are regenerated
 * per run (gitignored), so live EOP files stay deterministic in-run.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "swephexp.h"
#include "sweph.h"
#include "swephlib.h"

struct swe_data swed;

int main(void) {
  int i, fl;
  double nutlo[2];
  static const double EJs[] = {
    2415020.0,    /* pre-Horizons: J2 clamp to beg_horizons */
    2437684.0,    /* just below beg_horizons */
    2437685.0,    /* just above: true file offset */
    2451545.0,    /* deep interior (bessel 4th order) */
    2460000.2,    /* finals-table region */
    2461045.0,    /* near today-file end */
    2461046.0,    /* finals-only region */
    2462000.0,    /* past file end: hold-flat upper */
  };
  static const int32 eflags[] = {SEFLG_JPLHOR, SEFLG_JPLHOR | SEFLG_SPEED};
  swe_set_ephe_path("../ephe");
  swe_set_jpl_file("de406.eph");
  if (!swed.jpl_file_is_open) {
    swe_set_jpl_file("de441.eph");
  }
  if (!swed.jpl_file_is_open || swed.eop_dpsi_loaded <= 0) {
    fprintf(stderr, "oracle_nut_eop: JPL+EOP preload failed\n");
    return 1;
  }
  fprintf(stderr, "MARK EB\n");
  for (i = 0; i < (int)(sizeof(EJs)/sizeof(EJs[0])); i++) {
    for (fl = 0; fl < 2; fl++) {
      /* default models (zeros), like the B matrix baseline */
      memset(swed.astro_models, 0, sizeof(swed.astro_models));
      swi_nutation(EJs[i], eflags[fl], nutlo);
      printf("EB %.17g %d -> %.17g %.17g\n", EJs[i], (int) eflags[fl],
	  nutlo[0], nutlo[1]);
    }
  }
  return 0;
}
