/* C oracle for nutation interpolation (swe_set_interpolate_nut).
 * Kinds:
 *   n <0|1>                            swe_set_interpolate_nut (state change)
 *   U ...                              swe_calc_ut (same layout as swecalc)
 *
 * Dates are spaced sub-day around epochs so the interpolation reuses the
 * three cached data points (t-1, t, t+1) and occasionally refills.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "swephexp.h"
#include "sweph.h"
#include "swephlib.h"

struct swe_data swed;

static void pr_serr(const char *serr) {
  const char *p;
  printf(" serr='");
  for (p = serr; *p; p++) {
    if (*p == '\n') printf("\\n");
    else putchar(*p);
  }
}

int main(void) {
  int i, k, ii, fl, d, m, retflag;
  double tjd_ut, xx[6];
  char serr[AS_MAXCH];
  static const int ipls[] = {SE_SUN, SE_MOON, SE_MARS};
  static const int32 iflags[] = {
    SEFLG_MOSEPH,
    SEFLG_MOSEPH | SEFLG_SPEED,
    SEFLG_SWIEPH,
    SEFLG_SWIEPH | SEFLG_SPEED,
  };
  static const double epochs[] = {
    2451545.0, 2460000.2, 2433282.42345905, 2700000.2,
  };
  static const double offs[] = {
    -0.5, 0.25, 0.75, 1.5, 2.5, 2.75,
  };
  swe_set_ephe_path("../ephe");

  for (m = 0; m < 2; m++) {
    swe_set_interpolate_nut(m == 1);
    printf("n %d\n", m);
    for (d = 0; d < (int)(sizeof(epochs)/sizeof(epochs[0])); d++) {
      for (i = 0; i < (int)(sizeof(offs)/sizeof(offs[0])); i++) {
	tjd_ut = epochs[d] + offs[i];
	for (ii = 0; ii < (int)(sizeof(ipls)/sizeof(ipls[0])); ii++) {
	  for (fl = 0; fl < (int)(sizeof(iflags)/sizeof(iflags[0])); fl++) {
	    memset(xx, 0, sizeof(xx));
	    memset(serr, 0, sizeof(serr));
	    retflag = swe_calc_ut(tjd_ut, ipls[ii], iflags[fl], xx, serr);
	    printf("U %d %.17g %d -> %d", ipls[ii], tjd_ut, (int) iflags[fl], retflag);
	    for (k = 0; k < 6; k++) printf(" %.17g", xx[k]);
	    pr_serr(serr);
	    printf("'\n");
	  }
	}
      }
    }
  }
  return 0;
}
