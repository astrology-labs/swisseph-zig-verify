/* C oracle for the topocentric machinery (SEFLG_TOPOCTR).
 * Kinds:
 *   V <geolon> <geolat> <geoalt>       swe_set_topo (state change)
 *   U ...                              swe_calc_ut (same layout as swecalc)
 *
 * SEFLG_TOPOCTR is OR'd into every flag combo. HELCTR/BARYCTR combos are
 * included to prove plaus_iflag clears them. TRUE_NODE/OSCU_APOG are
 * included to pin their (geocentric) TOPOCTR behavior.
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
  int i, ii, fl, d, s, retflag;
  double tjd_ut, xx[6];
  char serr[AS_MAXCH];
  static const int ipls[] = {SE_SUN, SE_MOON, SE_MERCURY, SE_VENUS, SE_MARS,
    SE_JUPITER, SE_SATURN, SE_URANUS, SE_NEPTUNE, SE_PLUTO,
    SE_MEAN_NODE, SE_MEAN_APOG, SE_EARTH,
    SE_TRUE_NODE, SE_OSCU_APOG};
  static const int32 iflags[] = {
    SEFLG_MOSEPH,
    SEFLG_MOSEPH | SEFLG_SPEED,
    SEFLG_MOSEPH | SEFLG_SPEED3,
    SEFLG_MOSEPH | SEFLG_SPEED | SEFLG_EQUATORIAL,
    SEFLG_MOSEPH | SEFLG_XYZ,
    SEFLG_MOSEPH | SEFLG_NONUT,
    SEFLG_MOSEPH | SEFLG_J2000,
    SEFLG_MOSEPH | SEFLG_TRUEPOS,
    SEFLG_MOSEPH | SEFLG_NOABERR,
    SEFLG_MOSEPH | SEFLG_HELCTR,
    SEFLG_MOSEPH | SEFLG_BARYCTR,
    SEFLG_SWIEPH,
    SEFLG_SWIEPH | SEFLG_SPEED,
    SEFLG_SWIEPH | SEFLG_SPEED3,
    SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_EQUATORIAL,
    SEFLG_SWIEPH | SEFLG_XYZ,
    SEFLG_SWIEPH | SEFLG_NONUT,
    SEFLG_SWIEPH | SEFLG_TRUEPOS,
    SEFLG_SWIEPH | SEFLG_NOABERR,
  };
  static const double sites[][3] = {
    {0, 0, 0},
    {13.5, 52.5, 50},
    {-74.0, 40.7, 10},
    {100, -70, 2000},
    {179.9, 89.9, 100},
    {-179.9, -89.9, -100},
    {12.345678, -23.456789, 3000.5},
  };
  static const double dates[] = {
    626000.2, 2433282.42345905, 2451545.0, 2460000.2, 2700000.2,
  };
  /* ephemeris file path (real SWIEPH files) */
  swe_set_ephe_path("../ephe");

  for (s = 0; s < (int)(sizeof(sites)/sizeof(sites[0])); s++) {
    swe_set_topo(sites[s][0], sites[s][1], sites[s][2]);
    printf("v %.17g %.17g %.17g\n", sites[s][0], sites[s][1], sites[s][2]);
    /* second call with same args: swe_set_topo early-returns */
    swe_set_topo(sites[s][0], sites[s][1], sites[s][2]);
    for (d = 0; d < (int)(sizeof(dates)/sizeof(dates[0])); d++) {
      tjd_ut = dates[d];
      for (ii = 0; ii < (int)(sizeof(ipls)/sizeof(ipls[0])); ii++) {
	for (fl = 0; fl < (int)(sizeof(iflags)/sizeof(iflags[0])); fl++) {
	  memset(xx, 0, sizeof(xx));
	  memset(serr, 0, sizeof(serr));
	  retflag = swe_calc_ut(tjd_ut, ipls[ii], SEFLG_TOPOCTR | iflags[fl], xx, serr);
	  printf("U %d %.17g %d -> %d", ipls[ii], tjd_ut, (int)(SEFLG_TOPOCTR | iflags[fl]), retflag);
	  for (i = 0; i < 6; i++) printf(" %.17g", xx[i]);
	  pr_serr(serr);
	  printf("'\n");
	}
      }
    }
  }
  return 0;
}
