/* Oracle for swe_nod_aps / swe_nod_aps_ut / swe_get_orbital_elements /
 * swe_orbit_max_min_true_distance / swe_gauquelin_sector.
 * Deterministic corpus, one line per case, doubles as %.17g.
 * Links the REAL swecl.c + sweph machinery; ../ephe set at start.
 * Kind tokens:
 *   c  swe_nod_aps(tjd_et, ipl, iflag, method) -> ret + xnasc[6] + xndsc[6]
 *      + xperi[6] + xaphe[6] + serr
 *   d  swe_nod_aps_ut(tjd_ut, ipl, iflag, method) -> same
 *   s  swe_get_orbital_elements(tjd_et, ipl, iflag) -> ret + dret[17] + serr
 *   t  swe_orbit_max_min_true_distance(tjd_et, ipl, iflag) -> ret
 *      + dmax + dmin + dtrue + serr
 *   u  swe_gauquelin_sector(t_ut, ipl, star, iflag, imeth, geopos,
 *      atpress, attemp) -> ret + dgsect + serr   (star '-' = none)
 *   v  swe_set_topo(geolon, geolat, geoalt)          (state change)
 * Compile:
 *   cc -g -O0 -ffp-contract=off -I.. oracle_osc.c swecl.o sweph.o swejpl.o \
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
    else putchar(*p);
  }
  /* no closing quote: caller prints it before the newline */
}

static void pg(double x) { printf(" %.17g", x); }

int main(void) {
  char serr[AS_MAXCH], name[AS_MAXCH];
  double xnasc[6], xndsc[6], xperi[6], xaphe[6];
  double dret[50], dgeo[3];
  double geopos[3];
  double tjd;
  int i, retval;

  swe_set_ephe_path("../ephe");

  /* dates across the range; the moon exercises Gmsm=geogr, outer planets
   * exercise NODBIT_OSCU_BAR, earth exercises the EMB shift */
  double dates[] = {2451544.5, 2451545.0, 2433000.5, 2469000.5, 2415020.0};
  int bodies[] = {SE_SUN, SE_MOON, SE_MERCURY, SE_VENUS, SE_MARS, SE_EARTH,
                  SE_JUPITER, SE_SATURN, SE_URANUS, SE_NEPTUNE, SE_PLUTO,
                  SE_CHIRON};
  /* method: 0 = mean default, MEAN, OSCU, OSCU_BAR, OSCU_BAR|FOPOINT,
   * OSCU|FOPOINT */
  int methods[] = {0, SE_NODBIT_MEAN, SE_NODBIT_OSCU,
                   SE_NODBIT_OSCU_BAR,
                   SE_NODBIT_OSCU_BAR | SE_NODBIT_FOPOINT,
                   SE_NODBIT_OSCU | SE_NODBIT_FOPOINT};
  int flags[] = {SEFLG_SWIEPH, SEFLG_MOSEPH,
                 SEFLG_SWIEPH | SEFLG_SPEED, SEFLG_MOSEPH | SEFLG_SPEED,
                 SEFLG_SWIEPH | SEFLG_HELCTR, SEFLG_SWIEPH | SEFLG_NONUT,
                 SEFLG_SWIEPH | SEFLG_J2000, SEFLG_SWIEPH | SEFLG_RADIANS,
                 SEFLG_SWIEPH | SEFLG_XYZ,
                 SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_NONUT | SEFLG_TRUEPOS};

  /* --- nod_aps: subset of bodies x methods x flags (full cross is huge) */
  int d, b, m, f;
  for (d = 0; d < 5; d++)
    for (b = 0; b < 12; b++)
      for (m = 0; m < 6; m++)
        for (f = 0; f < 10; f++) {
          if ((d + b + m + f) % 3 != 0) continue; /* deterministic subsample */
          memset(serr, 0, sizeof(serr));
          for (i = 0; i < 6; i++) { xnasc[i] = 0; xndsc[i] = 0; xperi[i] = 0; xaphe[i] = 0; }
          retval = swe_nod_aps(dates[d], bodies[b], flags[f], methods[m],
                               xnasc, xndsc, xperi, xaphe, serr);
          printf("n1 %d %.17g %d %d -> %d", bodies[b], dates[d], flags[f],
                 methods[m], retval);
          for (i = 0; i < 6; i++) pg(xnasc[i]);
          for (i = 0; i < 6; i++) pg(xndsc[i]);
          for (i = 0; i < 6; i++) pg(xperi[i]);
          for (i = 0; i < 6; i++) pg(xaphe[i]);
          pr_serr(serr);
          printf("'\n");
        }

  /* --- nod_aps_ut: same subsample with the UT wrapper */
  for (d = 0; d < 5; d++)
    for (b = 0; b < 12; b++)
      for (m = 0; m < 6; m++)
        for (f = 0; f < 10; f++) {
          if ((d + b + m + f) % 5 != 0) continue;
          memset(serr, 0, sizeof(serr));
          for (i = 0; i < 6; i++) { xnasc[i] = 0; xndsc[i] = 0; xperi[i] = 0; xaphe[i] = 0; }
          retval = swe_nod_aps_ut(dates[d], bodies[b], flags[f], methods[m],
                                  xnasc, xndsc, xperi, xaphe, serr);
          printf("n2 %d %.17g %d %d -> %d", bodies[b], dates[d], flags[f],
                 methods[m], retval);
          for (i = 0; i < 6; i++) pg(xnasc[i]);
          for (i = 0; i < 6; i++) pg(xndsc[i]);
          for (i = 0; i < 6; i++) pg(xperi[i]);
          for (i = 0; i < 6; i++) pg(xaphe[i]);
          pr_serr(serr);
          printf("'\n");
        }

  /* --- error cases: nodes/apogees themselves */
  {
    int bad[] = {SE_MEAN_NODE, SE_TRUE_NODE, SE_MEAN_APOG, SE_OSCU_APOG,
                 SE_INTP_APOG, SE_INTP_PERG, -5};
    for (i = 0; i < 7; i++) {
      memset(serr, 0, sizeof(serr));
      retval = swe_nod_aps(2451544.5, bad[i], SEFLG_SWIEPH, 0,
                           xnasc, xndsc, xperi, xaphe, serr);
      printf("n1 %d %.17g %d %d -> %d", bad[i], 2451544.5, SEFLG_SWIEPH, 0,
             retval);
      for (int q = 0; q < 6; q++) pg(xnasc[q]);
      for (int q = 0; q < 6; q++) pg(xndsc[q]);
      for (int q = 0; q < 6; q++) pg(xperi[q]);
      for (int q = 0; q < 6; q++) pg(xaphe[q]);
      pr_serr(serr);
      printf("'\n");
    }
  }

  /* --- swe_get_orbital_elements --- */
  int eflags[] = {SEFLG_SWIEPH, SEFLG_MOSEPH,
                  SEFLG_SWIEPH | SEFLG_HELCTR, SEFLG_SWIEPH | SEFLG_ORBEL_AA,
                  SEFLG_MOSEPH | SEFLG_ORBEL_AA};
  for (d = 0; d < 5; d++)
    for (b = 0; b < 12; b++)
      for (f = 0; f < 5; f++) {
        memset(serr, 0, sizeof(serr));
        for (i = 0; i < 50; i++) dret[i] = 0;
        retval = swe_get_orbital_elements(dates[d], bodies[b], eflags[f],
                                          dret, serr);
        printf("o1 %d %.17g %d -> %d", bodies[b], dates[d], eflags[f], retval);
        for (i = 0; i < 17; i++) pg(dret[i]);
        pr_serr(serr);
        printf("'\n");
      }

  /* --- swe_orbit_max_min_true_distance --- */
  int tflags[] = {SEFLG_SWIEPH, SEFLG_MOSEPH,
                  SEFLG_SWIEPH | SEFLG_HELCTR, SEFLG_SWIEPH | SEFLG_BARYCTR};
  for (d = 0; d < 5; d++)
    for (b = 0; b < 12; b++)
      for (f = 0; f < 4; f++) {
        memset(serr, 0, sizeof(serr));
        double dmax = 0, dmin = 0, dtrue = 0;
        retval = swe_orbit_max_min_true_distance(dates[d], bodies[b], tflags[f],
                                                 &dmax, &dmin, &dtrue, serr);
        printf("o2 %d %.17g %d -> %d", bodies[b], dates[d], tflags[f], retval);
        pg(dmax); pg(dmin); pg(dtrue);
        pr_serr(serr);
        printf("'\n");
      }

  /* --- swe_gauquelin_sector: methods 0..3, planets + stars, sites --- */
  {
    double sites[][3] = {{13.5, 52.5, 40}, {-74.0, 40.7, 10}, {0, 65, 0}};
    const char *stars[] = {"-", "Sirius", "Aldebaran"};
    int gs[] = {SE_SUN, SE_MOON, SE_MERCURY, SE_MARS, SE_JUPITER, SE_PLUTO};
    int s, n, m2, f2;
    for (s = 0; s < 3; s++)
      for (d = 0; d < 5; d++)
        for (m2 = 0; m2 < 4; m2++) {
          /* planets */
          for (n = 0; n < 6; n++) {
            geopos[0] = sites[s][0]; geopos[1] = sites[s][1]; geopos[2] = sites[s][2];
            memset(serr, 0, sizeof(serr));
            double dgsect = 0;
            retval = swe_gauquelin_sector(dates[d], gs[n], NULL, SEFLG_SWIEPH,
                                          m2, geopos, 1013.25, 10, &dgsect, serr);
            printf("g1 %d %.17g '%s' %d %d %.17g %.17g -> %d",
                   gs[n], dates[d], stars[0], SEFLG_SWIEPH, m2,
                   geopos[0], geopos[1], retval);
            pg(dgsect);
            pr_serr(serr);
            printf("'\n");
          }
          /* stars (methods 0..3) */
          for (f2 = 1; f2 < 3; f2++) {
            geopos[0] = sites[s][0]; geopos[1] = sites[s][1]; geopos[2] = sites[s][2];
            memset(serr, 0, sizeof(serr));
            strcpy(name, stars[f2]);
            double dgsect = 0;
            retval = swe_gauquelin_sector(dates[d], 0, name, SEFLG_SWIEPH,
                                          m2, geopos, 1013.25, 10, &dgsect, serr);
            printf("g1 %d %.17g '%s' %d %d %.17g %.17g -> %d",
                   0, dates[d], stars[f2], SEFLG_SWIEPH, m2,
                   geopos[0], geopos[1], retval);
            pg(dgsect);
            pr_serr(serr);
            printf("'\n");
          }
        }
    /* topo variant (v state + SEFLG_TOPOCTR) */
    printf("tp %.17g %.17g %.17g\n", sites[0][0], sites[0][1], sites[0][2]);
    swe_set_topo(sites[0][0], sites[0][1], sites[0][2]);
    for (d = 0; d < 5; d++)
      for (n = 0; n < 4; n++)
        for (m2 = 0; m2 < 2; m2++) {
          double dgsect = 0;
          memset(serr, 0, sizeof(serr));
          retval = swe_gauquelin_sector(dates[d], gs[n], NULL,
                                        SEFLG_SWIEPH | SEFLG_TOPOCTR,
                                        m2, geopos, 1013.25, 10, &dgsect, serr);
          printf("g1 %d %.17g '%s' %d %d %.17g %.17g -> %d",
                 gs[n], dates[d], stars[0], SEFLG_SWIEPH | SEFLG_TOPOCTR, m2,
                 geopos[0], geopos[1], retval);
          pg(dgsect);
          pr_serr(serr);
          printf("'\n");
        }
  }

  (void) tjd; (void) name;
  return 0;
}
