/* Oracle for swe_pheno / swe_pheno_ut.
 * Deterministic corpus, one line per case, doubles as %.17g.
 * Links the REAL sweph machinery (swe_calc inside swe_pheno needs the
 * ephemeris files; ../ephe is set at start, as in oracle_swecalc.c).
 * Kind tokens:
 *   p  swe_pheno(tjd, ipl, iflag) -> retflag + attr[20] + serr
 *   q  swe_pheno_ut(tjd_ut, ipl, iflag) -> retflag + attr[20] + serr
 *   v  swe_set_topo(geolon, geolat, geoalt)          (state change)
 * Compile:
 *   cc -g -O0 -ffp-contract=off -I.. oracle_pheno.c sweph.o swejpl.o \
 *      swemplan.o swemmoon.o swephlib.o swedate.o swehouse.o -lm
 */
#include <stdio.h>
#include <string.h>
#include "swephexp.h"

static void pr_serr(const char *serr) {
  const char *p;
  if (serr == NULL) return;
  printf(" serr='");
  for (p = serr; *p; p++) {
    if (*p == '\n') printf("\\n");
    else if (*p == '\\') printf("\\\\");
    else putchar(*p);
  }
  /* NB: no closing quote here — main prints the "'" before the newline
   * (same convention as oracle_swecalc.c) */
}

static void pg(double x) { printf(" %.17g", x); }

int main(void) {
  char serr[AS_MAXCH];
  double attr[20];
  double tjd, tjd_ut;
  int ipl, iflag, retflag, i;

  swe_set_ephe_path("../ephe");

  /* date range: 1900..2100 in steps of 200 days (covers all magnitude
   * formulas incl. Neptune's time-dependent branch), plus epoch edges */
  double dates[] = {2415020.0, 2415220.0, 2419020.0, 2433000.5, 2437000.5,
                    2444239.4, 2444239.5, 2444239.6, 2451544.4, 2451544.5,
                    2451544.6, 2451545.0, 2455000.5, 2469000.5, 2475000.5};
  /* bodies: sun, moon, mercury, venus, mars, jupiter, saturn, uranus,
   * neptune, pluto, mean node, true node, mean apog, oscu apog, earth,
   * chiron + asteroid number (Icarus 101566) */
  int bodies[] = {SE_SUN, SE_MOON, SE_MERCURY, SE_VENUS, SE_MARS,
                  SE_JUPITER, SE_SATURN, SE_URANUS, SE_NEPTUNE, SE_PLUTO,
                  SE_MEAN_NODE, SE_TRUE_NODE, SE_MEAN_APOG, SE_OSCU_APOG,
                  SE_EARTH, SE_CHIRON, SE_AST_OFFSET + 1566};
  /* flags: ephemeris x truepos x topocentric */
  int flags[] = {SEFLG_MOSEPH, SEFLG_SWIEPH,
                 SEFLG_MOSEPH | SEFLG_TRUEPOS, SEFLG_SWIEPH | SEFLG_TRUEPOS,
                 SEFLG_SWIEPH | SEFLG_SPEED, SEFLG_SWIEPH | SEFLG_NONUT,
                 SEFLG_SWIEPH | SEFLG_J2000, SEFLG_MOSEPH | SEFLG_J2000};

  for (int d = 0; d < 15; d++)
    for (int b = 0; b < 17; b++)
      for (int f = 0; f < 8; f++) {
        memset(serr, 0, sizeof(serr));
        memset(attr, 0, sizeof(attr));
        retflag = swe_pheno(dates[d], bodies[b], flags[f], attr, serr);
        printf("p %d %.17g %d -> %d", bodies[b], dates[d], flags[f], retflag);
        for (i = 0; i < 6; i++) pg(attr[i]);
        pr_serr(serr);
        printf("'\n");
      }

  /* swe_pheno_ut: fewer dates/bodies (calls swe_pheno internally) */
  double duts[] = {2415020.0, 2444239.5, 2451544.5, 2451545.0, 2469000.5};
  for (int d = 0; d < 5; d++)
    for (int b = 0; b < 17; b++)
      for (int f = 0; f < 4; f++) {
        memset(serr, 0, sizeof(serr));
        memset(attr, 0, sizeof(attr));
        retflag = swe_pheno_ut(duts[d], bodies[b], flags[f], attr, serr);
        printf("q %d %.17g %d -> %d", bodies[b], duts[d], flags[f], retflag);
        for (i = 0; i < 6; i++) pg(attr[i]);
        pr_serr(serr);
        printf("'\n");
      }

  /* topocentric pheno (attr[5] topocentric parallax branch) */
  {
    double sites[][3] = {{13.5, 52.5, 40}, {-74.0, 40.7, 10}, {0, 65, 0}};
    int topoflags[] = {SEFLG_SWIEPH | SEFLG_TOPOCTR, SEFLG_MOSEPH | SEFLG_TOPOCTR,
                       SEFLG_SWIEPH | SEFLG_TOPOCTR | SEFLG_SPEED,
                       SEFLG_SWIEPH | SEFLG_TOPOCTR | SEFLG_TRUEPOS};
    for (int s = 0; s < 3; s++) {
      printf("w %.17g %.17g %.17g\n", sites[s][0], sites[s][1], sites[s][2]);
      swe_set_topo(sites[s][0], sites[s][1], sites[s][2]);
      for (int d = 0; d < 5; d++)
        for (int b = 0; b < 3; b++)
          for (int f = 0; f < 4; f++) {
            memset(serr, 0, sizeof(serr));
            memset(attr, 0, sizeof(attr));
            retflag = swe_pheno(duts[d], bodies[b], topoflags[f], attr, serr);
            printf("p %d %.17g %d -> %d", bodies[b], duts[d], topoflags[f], retflag);
            for (i = 0; i < 6; i++) pg(attr[i]);
            pr_serr(serr);
            printf("'\n");
            memset(serr, 0, sizeof(serr));
            memset(attr, 0, sizeof(attr));
            retflag = swe_pheno_ut(duts[d], bodies[b], topoflags[f], attr, serr);
            printf("q %d %.17g %d -> %d", bodies[b], duts[d], topoflags[f], retflag);
            for (i = 0; i < 6; i++) pg(attr[i]);
            pr_serr(serr);
            printf("'\n");
          }
    }
  }

  (void) tjd; (void) tjd_ut; (void) ipl; (void) iflag;
  return 0;
}
