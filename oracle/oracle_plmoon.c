/* C oracle for planetary moons / CENTER_BODY (swe_calc_ut with SEFLG_CENTER_BODY / 9nxx ipl).
 * Kinds:
 *   U ...                              swe_calc_ut (same layout as swecalc)
 *   pn <ipl> -> <ret> '<name>'         swe_get_planet_name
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

static void one(double tjd_ut, int ipl, int32 iflag) {
  double xx[6];
  char serr[AS_MAXCH];
  int retflag;
  memset(xx, 0, sizeof(xx));
  memset(serr, 0, sizeof(serr));
  retflag = swe_calc_ut(tjd_ut, ipl, iflag, xx, serr);
  printf("U %d %.17g %d -> %d", ipl, tjd_ut, (int) iflag, retflag);
  for (int i = 0; i < 6; i++) printf(" %.17g", xx[i]);
  pr_serr(serr);
  printf("'\n");
}

static void one_name(int ipl) {
  char s[AS_MAXCH];
  char *retp;
  memset(s, 0, sizeof(s));
  retp = swe_get_planet_name(ipl, s);
  printf("pn %d -> %d '%s'", ipl, retp != NULL ? 0 : -1, s);
  printf("\n");
}

int main(void) {
  int i, ii, fl, d, retflag;
  double tjd_ut, xx[6];
  char serr[AS_MAXCH], s[AS_MAXCH];
  /* ephemeris path + main asteroid file for planet barycenters */
  swe_set_ephe_path("../ephe");

  /*************** swe_calc_ut over moons/COB flags/dates ***************/
  static const int ipls[] = {
    9401, 9402, 9501, 9502, 9503, 9504, 9505,
    9601, 9602, 9603, 9604, 9605, 9606, 9607, 9608,
    9701, 9702, 9703, 9704, 9705,
    9801, 9802, 9803, 9804, 9805, 9806, 9807, 9808,
    9901, 9902, 9903, 9904, 9905,
    9599, 9699, 9799, 9899, 9999,
  };
  static const int32 cflags[] = {
    SEFLG_MOSEPH,
    SEFLG_MOSEPH | SEFLG_SPEED,
    SEFLG_SWIEPH,
    SEFLG_SWIEPH | SEFLG_SPEED,
    SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_EQUATORIAL,
    SEFLG_SWIEPH | SEFLG_NONUT,
    SEFLG_SWIEPH | SEFLG_TRUEPOS,
    SEFLG_SWIEPH | SEFLG_CENTER_BODY,
    SEFLG_JPLEPH,
    SEFLG_JPLEPH | SEFLG_SPEED,
    SEFLG_SWIEPH | SEFLG_SPEED3,
    SEFLG_SWIEPH | SEFLG_SPEED3 | SEFLG_EQUATORIAL,
    SEFLG_SWIEPH | SEFLG_HELCTR,
    SEFLG_SWIEPH | SEFLG_BARYCTR,
  };
  static const double dates[] = {
    2451545.0, 2460000.2, 2000000.2, 626000.2, 1500000.2,
  };
  for (d = 0; d < (int)(sizeof(dates)/sizeof(dates[0])); d++) {
    tjd_ut = dates[d];
    for (ii = 0; ii < (int)(sizeof(ipls)/sizeof(ipls[0])); ii++) {
      for (fl = 0; fl < (int)(sizeof(cflags)/sizeof(cflags[0])); fl++) {
	one(tjd_ut, ipls[ii], cflags[fl]);
      }
    }
  }
  /* center of body for planets: swe_calc_ut(planet_ipl, SEFLG_CENTER_BODY) */
  {
    static const int cob_ipls[] = {
      SE_MARS, SE_JUPITER, SE_SATURN, SE_URANUS, SE_NEPTUNE, SE_PLUTO,
    };
    static const int32 cob_flags[] = {
      SEFLG_SWIEPH, SEFLG_SWIEPH | SEFLG_SPEED,
      SEFLG_MOSEPH,
      SEFLG_SWIEPH | SEFLG_HELCTR,
      SEFLG_SWIEPH | SEFLG_BARYCTR,
    };
    for (d = 0; d < (int)(sizeof(dates)/sizeof(dates[0])); d++) {
      tjd_ut = dates[d];
      for (ii = 0; ii < (int)(sizeof(cob_ipls)/sizeof(cob_ipls[0])); ii++) {
	for (fl = 0; fl < (int)(sizeof(cob_flags)/sizeof(cob_flags[0])); fl++) {
	  one(tjd_ut, cob_ipls[ii], SEFLG_CENTER_BODY | cob_flags[fl]);
	}
      }
    }
  }
  /* beyond-range dates: exercise the earth-first error chain and
   * (if the sepm tfend is below J3000) the "plan. moon No." range serr.
   * 9803 has no file -> file-not-found parity. */
  {
    static const double oor_dates[] = { 100000.0, 3900000.0 };
    static const int32 oor_flags[] = { SEFLG_SWIEPH, SEFLG_SWIEPH | SEFLG_SPEED, SEFLG_MOSEPH };
    for (d = 0; d < (int)(sizeof(oor_dates)/sizeof(oor_dates[0])); d++)
      for (ii = 0; ii < (int)(sizeof(ipls)/sizeof(ipls[0])); ii++)
	for (fl = 0; fl < (int)(sizeof(oor_flags)/sizeof(oor_flags[0])); fl++)
	  one(oor_dates[d], ipls[ii], oor_flags[fl]);
  }
  /* raw-file test flag: guards at sweph.c:421/426 are skipped */
  one(2451545.0, 9401, SEFLG_TEST_PLMOON);
  one(2451545.0, 9999, SEFLG_TEST_PLMOON);
  /*************** swe_get_planet_name for moons/COB ***************/
  {
    static const int nipls[] = {
      9401, 9402, 9501, 9502, 9503, 9504, 9505,
      9601, 9602, 9603, 9604, 9605, 9606, 9607, 9608,
      9701, 9702, 9703, 9704, 9705,
      9801, 9802, 9803, 9804, 9805, 9806, 9807, 9808,
      9901, 9902, 9903, 9904, 9905,
      9599, 9699, 9799, 9899, 9999,
    };
    for (ii = 0; ii < (int)(sizeof(nipls)/sizeof(nipls[0])); ii++) {
      one_name(nipls[ii]);
    }
  }
  /* epheflag-switch exercises */
  one(2451545.0, 9401, SEFLG_MOSEPH);
  one(2451545.0, 9401, SEFLG_SWIEPH);
  one(2451545.0, 4, SEFLG_SWIEPH);
  one(2451545.0, 4, SEFLG_SWIEPH | SEFLG_CENTER_BODY);
  /* topocentric COB/moon */
  swe_set_topo(13.5, 47.5, 300);
  printf("v 13.5 47.5 300\n");
  {
    static const double tdates[] = { 2451545.0, 2460000.2 };
    static const int32 tflags[] = {
      SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_TOPOCTR,
      SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_TOPOCTR | SEFLG_EQUATORIAL,
    };
    static const int tipls[] = { SE_JUPITER, SE_PLUTO, 9401, 9501, 9999 };
    for (d = 0; d < (int)(sizeof(tdates)/sizeof(tdates[0])); d++)
      for (ii = 0; ii < (int)(sizeof(tipls)/sizeof(tipls[0])); ii++)
	for (fl = 0; fl < (int)(sizeof(tflags)/sizeof(tflags[0])); fl++)
	  one(tdates[d], tipls[ii], tflags[fl]);
  }
  return 0;
}
