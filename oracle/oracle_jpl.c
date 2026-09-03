/* C oracle for the JPL ephemeris machinery (swejpl + SEFLG_JPLEPH).
 * Kinds:
 *   j <fname>                          swe_set_jpl_file (state change)
 *   U ...                              swe_calc_ut (same layout as swecalc)
 *
 * The three DE files on disk (de200/de406/de441) are exercised over their
 * coverage ranges, including range edges and out-of-range dates, with
 * JPLHOR/JPLHOR_APPROX (EOP-gated) and interleaved MOSEPH/SWIEPH calls
 * that force the epheflag-switch JPL close/reopen path.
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

static const int ipls[] = {SE_SUN, SE_MOON, SE_MERCURY, SE_VENUS, SE_MARS,
  SE_JUPITER, SE_SATURN, SE_URANUS, SE_NEPTUNE, SE_PLUTO, SE_EARTH,
  SE_MEAN_NODE, SE_TRUE_NODE, SE_OSCU_APOG, SE_MEAN_APOG};
static const int32 iflags[] = {
  SEFLG_JPLEPH,
  SEFLG_JPLEPH | SEFLG_SPEED,
  SEFLG_JPLEPH | SEFLG_SPEED3,
  SEFLG_JPLEPH | SEFLG_SPEED | SEFLG_EQUATORIAL,
  SEFLG_JPLEPH | SEFLG_XYZ,
  SEFLG_JPLEPH | SEFLG_NONUT,
  SEFLG_JPLEPH | SEFLG_TRUEPOS,
  SEFLG_JPLEPH | SEFLG_NOABERR,
  SEFLG_JPLEPH | SEFLG_NOGDEFL,
  SEFLG_JPLEPH | SEFLG_JPLHOR,
  SEFLG_JPLEPH | SEFLG_JPLHOR_APPROX,
  SEFLG_JPLEPH | SEFLG_ICRS,
  SEFLG_JPLEPH | SEFLG_JPLHOR | SEFLG_SPEED | SEFLG_EQUATORIAL,
  SEFLG_MOSEPH,
  SEFLG_SWIEPH,
};

static void gen_dates(const double *dates, int ndates) {
  int d, ii, fl;
  double tjd_ut;
  for (d = 0; d < ndates; d++) {
    tjd_ut = dates[d];
    for (ii = 0; ii < (int)(sizeof(ipls)/sizeof(ipls[0])); ii++) {
      for (fl = 0; fl < (int)(sizeof(iflags)/sizeof(iflags[0])); fl++) {
	one(tjd_ut, ipls[ii], iflags[fl]);
      }
    }
  }
}

int main(void) {
  double tjd_ut;
  swe_set_ephe_path("../ephe");

  /* --- de200: coverage 2305424.5 .. 2524656.5 --- */
  swe_set_jpl_file("../ephe/de200.eph");
  printf("j ../ephe/de200.eph\n");
  {
    static const double dates[] = {
      2305425.5, 2305424.5, 2305423.5,	    /* start edge + out of range */
      2433282.42345905, 2451545.0, 2460000.2,
      2524655.5, 2524656.5, 2524657.5,	    /* end edge + out of range */
    };
    gen_dates(dates, 9);
  }
  /* interleave: MOSEPH/SWIEPH switch closes the JPL file */
  tjd_ut = 2451545.0;
  one(tjd_ut, SE_SUN, SEFLG_MOSEPH);
  one(tjd_ut, SE_MOON, SEFLG_JPLEPH);	/* reopens */

  /* --- de406: coverage 625296.5 .. 2817168.5 --- */
  swe_set_jpl_file("../ephe/de406.eph");
  printf("j ../ephe/de406.eph\n");
  {
    static const double dates[] = {
      625297.5, 625296.5, 625295.5,
      626000.2, 1000000.2, 1500000.2, 2000000.2, 2451545.0, 2700000.2,
      2817167.5, 2817168.5, 2817169.5,
    };
    gen_dates(dates, 12);
  }
  one(2451545.0, SE_SUN, SEFLG_SWIEPH);
  one(2451545.0, SE_SUN, SEFLG_JPLEPH);

  /* --- de441: widest coverage --- */
  swe_set_jpl_file("../ephe/de441.eph");
  printf("j ../ephe/de441.eph\n");
  {
    static const double dates[] = {
      626000.2, 1000000.2, 1500000.2, 2000000.2, 2451545.0,
      2460000.2, 2700000.2, 2817000.8,
    };
    gen_dates(dates, 8);
  }

  /* --- topocentric with JPL (observer + EOP/ser messages) --- */
  swe_set_topo(13.5, 52.5, 50);
  printf("v 13.5 52.5 50\n");
  {
    static const double dates[] = {2451545.0, 2460000.2};
    int d;
    for (d = 0; d < 2; d++) {
      one(dates[d], SE_MOON, SEFLG_JPLEPH | SEFLG_TOPOCTR);
      one(dates[d], SE_MOON, SEFLG_JPLEPH | SEFLG_TOPOCTR | SEFLG_SPEED);
      one(dates[d], SE_SUN, SEFLG_JPLEPH | SEFLG_TOPOCTR | SEFLG_SPEED);
    }
  }
  /* --- ayanamsa with JPLEPH (delta-T with jpldenum) --- */
  {
    double daya;
    int32 retflag;
    char serr[AS_MAXCH];
    static const double dates[] = {2451545.0, 2460000.2, 626000.2};
    int d;
    for (d = 0; d < 3; d++) {
      memset(&daya, 0, sizeof(daya));
      memset(serr, 0, sizeof(serr));
      retflag = swe_get_ayanamsa_ex_ut(dates[d], SEFLG_JPLEPH, &daya, serr);
      printf("Q %.17g %d -> %d %.17g", dates[d], (int) SEFLG_JPLEPH, retflag, daya);
      pr_serr(serr);
      printf("'\n");
    }
  }
  return 0;
}
