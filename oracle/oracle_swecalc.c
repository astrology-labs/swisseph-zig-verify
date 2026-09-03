/* C oracle for swe_calc differential testing (Moshier pipeline).
 * Runs the ORIGINAL C code (sweph.c + swemplan/swemmoon/swephlib/swedate)
 * over a deterministic corpus. One line per case, doubles as %.17g.
 *
 * SEFLG_MOSEPH only (file-based ephemerides and sidereal/topocentric/
 * center-body/true-node modes are deferred, see plan). SEFLG_JPLHOR is
 * excluded by plaus_iflag itself when no EOP data is loaded.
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
  int i, k, retflag;
  double tjd_ut, xx[6];
  char serr[AS_MAXCH];
  static const int ipls[] = {SE_SUN, SE_MOON, SE_MERCURY, SE_VENUS, SE_MARS,
    SE_JUPITER, SE_SATURN, SE_URANUS, SE_NEPTUNE, SE_PLUTO,
    SE_MEAN_NODE, SE_MEAN_APOG, SE_EARTH,
    SE_TRUE_NODE, SE_OSCU_APOG};
  /* flag combos: base MOSEPH + variations */
  static const int32 iflags[] = {
    SEFLG_MOSEPH,
    SEFLG_MOSEPH | SEFLG_SPEED,
    SEFLG_MOSEPH | SEFLG_SPEED3,
    SEFLG_MOSEPH | SEFLG_SPEED | SEFLG_EQUATORIAL,
    SEFLG_MOSEPH | SEFLG_SPEED | SEFLG_XYZ,
    SEFLG_MOSEPH | SEFLG_RADIANS,
    SEFLG_MOSEPH | SEFLG_J2000,
    SEFLG_MOSEPH | SEFLG_NONUT,
    SEFLG_MOSEPH | SEFLG_TRUEPOS,
    SEFLG_MOSEPH | SEFLG_NOABERR,
    SEFLG_MOSEPH | SEFLG_NOGDEFL,
    SEFLG_MOSEPH | SEFLG_HELCTR,
    SEFLG_MOSEPH | SEFLG_BARYCTR,
    SEFLG_MOSEPH | SEFLG_SPEED | SEFLG_HELCTR,
    SEFLG_MOSEPH | SEFLG_SPEED | SEFLG_NONUT | SEFLG_J2000 | SEFLG_XYZ | SEFLG_EQUATORIAL,
    SEFLG_SWIEPH,
    SEFLG_SWIEPH | SEFLG_SPEED,
    SEFLG_SWIEPH | SEFLG_SPEED3,
    SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_EQUATORIAL,
    SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_XYZ,
    SEFLG_SWIEPH | SEFLG_RADIANS,
    SEFLG_SWIEPH | SEFLG_J2000,
    SEFLG_SWIEPH | SEFLG_NONUT,
    SEFLG_SWIEPH | SEFLG_TRUEPOS,
    SEFLG_SWIEPH | SEFLG_NOABERR,
    SEFLG_SWIEPH | SEFLG_NOGDEFL,
    SEFLG_SWIEPH | SEFLG_HELCTR,
    SEFLG_SWIEPH | SEFLG_BARYCTR,
    SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_HELCTR,
    SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_NONUT | SEFLG_J2000 | SEFLG_XYZ | SEFLG_EQUATORIAL,
  };
  const double start = 626000.2;
  const double end = 2817000.8;
  const double step = 846.8;
  long n = (long) ((end - start) / step);
  long kk;
  int ii, fl;

  /* ephemeris file path (real SWIEPH files) */
  swe_set_ephe_path("../ephe");

  /* progress markers */
  for (kk = 0; kk <= n; kk++) {
    tjd_ut = start + kk * step;
    for (ii = 0; ii < (int)(sizeof(ipls)/sizeof(ipls[0])); ii++) {
      for (fl = 0; fl < (int)(sizeof(iflags)/sizeof(iflags[0])); fl++) {
	memset(xx, 0, sizeof(xx));
	memset(serr, 0, sizeof(serr));
	retflag = swe_calc_ut(tjd_ut, ipls[ii], iflags[fl], xx, serr);
	printf("U %d %.17g %d -> %d", ipls[ii], tjd_ut, (int) iflags[fl], retflag);
	for (i = 0; i < 6; i++) printf(" %.17g", xx[i]);
	pr_serr(serr);
	printf("'\n");
      }
    }
  }
  /* boundary + special dates */
  {
    static const double edges[] = {
      J2000, 2437846.5, 2378131.5, 2525323.5,
      MOSHPLEPH_START - 0.3, MOSHPLEPH_START - 0.3 - 1,
      MOSHPLEPH_END + 0.3, MOSHPLEPH_END + 0.3 + 1,
    };
    int e;
    for (e = 0; e < (int)(sizeof(edges)/sizeof(edges[0])); e++) {
      tjd_ut = edges[e];
      for (ii = 0; ii < (int)(sizeof(ipls)/sizeof(ipls[0])); ii++) {
	for (fl = 0; fl < (int)(sizeof(iflags)/sizeof(iflags[0])); fl++) {
	  memset(xx, 0, sizeof(xx));
	  memset(serr, 0, sizeof(serr));
	  retflag = swe_calc_ut(tjd_ut, ipls[ii], iflags[fl], xx, serr);
	  printf("U %d %.17g %d -> %d", ipls[ii], tjd_ut, (int) iflags[fl], retflag);
	  for (i = 0; i < 6; i++) printf(" %.17g", xx[i]);
	  pr_serr(serr);
	  printf("'\n");
	}
      }
    }
  }
  return 0;
}
