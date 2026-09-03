/* Oracle for the swecl refraction + horizon-transform primitives.
 * Deterministic corpus, one line per case, doubles as %.17g.
 * Links ONLY swecl-layer code that needs no swe_calc state:
 *   - swe_refrac / swe_refrac_extended / swe_set_lapse_rate (pure)
 *   - swe_azalt / swe_azalt_rev with SE_EQU2HOR / SE_HOR2EQU
 *     (pure once swe_sidtime is available; no swe_calc call on those flags)
 * Kind tokens:
 *   r  swe_refrac(inalt, atpress, attemp, calc_flag)
 *   e  swe_refrac_extended(inalt, geoalt, atpress, attemp, lapse_rate, flag)
 *   l  swe_set_lapse_rate(x)                      (state change)
 *   o  swe_azalt(tjd_ut, flag, geopos, p, t, xin) -> xaz[3]
 *   b  swe_azalt_rev(tjd_ut, flag, geopos, xin) -> xout[2]
 *   R  refresh dctx moon denum (state no-op; mirrored in Zig)
 * Compile:
 *   cc -g -O0 -ffp-contract=off -I.. oracle_swecl.c swecl.o sweph.o \
 *      swejpl.o swemplan.o swemmoon.o swephlib.o swedate.o swehouse.o -lm
 */
#include <stdio.h>
#include <string.h>
#include "swephexp.h"

static void pr_esc(const char *s) {
  const char *p;
  for (p = s; *p; p++) {
    if (*p == '\n') printf("\\n");
    else if (*p == '\\') printf("\\\\");
    else putchar(*p);
  }
}

/* print %.17g with C's default %g exponent style */
static void pg(double x) { printf(" %.17g", x); }

int main(void) {
  double dret[4];
  double xin[3], xaz[3], xout[2];
  double geopos[3];
  int flag, i;
  double tjd_ut, atpress, attemp, lapse;

  /* sweep 1: swe_refrac — inalt across the discontinuities
   * (-90..90 step 0.13), pressures 0/970/1013.25/1050,
   * temps -30/-10/0/15/40, both calc flags */
  {
    double alts[] = {-90, -60.7, -40.33, -20.11, -5.2, -5, -4.99, -4.3285,
                     -2, 0, 0.5, 5.11, 7.31, 14.999, 15, 15.01, 30, 60,
                     89.89158, 89.9225, 89.99, 90};
    double pres[] = {0, 970, 1013.25, 1050};
    double temp[] = {-30, -10, 0, 15, 40};
    int j, k, fl;
    for (j = 0; j < 22; j++)
      for (k = 0; k < 4; k++)
        for (i = 0; i < 5; i++)
          for (fl = 0; fl < 2; fl++)
            printf("r %.17g %.17g %.17g %d -> %.17g\n",
                   alts[j], pres[k], temp[i], fl,
                   swe_refrac(alts[j], pres[k], temp[i], fl));
  }

  /* sweep 2: swe_refrac_extended — inalt (-15..95), geoalt
   * (-500/0/10/100/5000/25000), press/temp grids, lapse rates
   * (default 0.0065, set_lapse_rate values), both flags */
  {
    double alts[] = {-30, -15, -11, -10.5, -10, -9, -5, -1, 0, 0.5, 2,
                     10, 30, 60, 89, 89.5, 90, 91, 120, 179, 180};
    double galt[] = {-500, 0, 10, 100, 5000, 25000};
    double pres[] = {900, 1013.25, 1050};
    double temp[] = {-20, 10, 35};
    int j, g, k, i, fl;
    double lapses[] = {0.0065, 0.0, 0.01, 0.0342};
    int li;
    for (li = 0; li < 4; li++) {
      swe_set_lapse_rate(lapses[li]);
      printf("l %.17g\n", lapses[li]);
      for (j = 0; j < 21; j++)
        for (g = 0; g < 6; g++)
          for (k = 0; k < 3; k++)
            for (i = 0; i < 3; i++)
              for (fl = 0; fl < 2; fl++) {
                memset(dret, 0, sizeof(dret));
                printf("e %.17g %.17g %.17g %.17g %d",
                       alts[j], galt[g], pres[k], temp[i], fl);
                printf(" ->");
                double ret = swe_refrac_extended(alts[j], galt[g], pres[k],
                                                 temp[i], lapses[li], fl, dret);
                pg(ret);
                for (int q = 0; q < 4; q++) pg(dret[q]);
                printf("\n");
              }
    }
  }

  /* sweep 3: swe_azalt + swe_azalt_rev, SE_EQU2HOR / SE_HOR2EQU only
   * (no swe_calc on those paths). Dates across the year (sidtime
   * variation), sites, RA/dec and az/alt inputs incl. edge values. */
  {
    double jduts[] = {2451544.5, 2451545.0, 2458000.5, 2415020.0,
                      2469000.5, 2400000.5};
    double sites[][3] = {
      {0, 0, 0}, {13.5, 52.5, 40}, {-74.0, 40.7, 10},
      {180, -65, 0}, {0, 65, 0}, {90, -33.9, 1200},
    };
    double rads[][2] = {
      {0, 0}, {90, 0}, {180, 0}, {270, 0},
      {100.5, 23.4}, {250.1, -15.2}, {359.99, 89.5},
      {359.99, -89.5}, {0.01, 45}, {200, -45},
    };
    double azalts[][2] = {
      {0, 0}, {180, 0}, {270, 10}, {90, 45}, {359.9, -5},
      {45, 89.99}, {225, -30}, {359.99, 0.01},
    };
    double press[] = {0, 1013.25};
    double temps[] = {10, 25};
    int d, s, n, fl, p, t;
    for (d = 0; d < 6; d++)
      for (s = 0; s < 6; s++)
        for (p = 0; p < 2; p++)
          for (t = 0; t < 2; t++) {
            geopos[0] = sites[s][0];
            geopos[1] = sites[s][1];
            geopos[2] = sites[s][2];
            /* equatorial -> horizon */
            for (n = 0; n < 10; n++) {
              xin[0] = rads[n][0]; xin[1] = rads[n][1]; xin[2] = 0;
              printf("o %.17g %d %.17g %.17g %.17g %.17g %.17g",
                     jduts[d], 1, geopos[0], geopos[1], geopos[2],
                     press[p], temps[t]);
              pg(xin[0]); pg(xin[1]);
              printf(" ->");
              swe_azalt(jduts[d], SE_EQU2HOR, geopos, press[p], temps[t],
                        xin, xaz);
              for (i = 0; i < 3; i++) pg(xaz[i]);
              printf("\n");
            }
            /* horizon -> equatorial (azalt_rev) + round trip */
            for (n = 0; n < 8; n++) {
              xin[0] = azalts[n][0]; xin[1] = azalts[n][1]; xin[2] = 0;
              printf("b %.17g %d %.17g %.17g %.17g",
                     jduts[d], 1, geopos[0], geopos[1], geopos[2]);
              pg(xin[0]); pg(xin[1]);
              printf(" ->");
              swe_azalt_rev(jduts[d], SE_HOR2EQU, geopos, xin, xout);
              for (i = 0; i < 2; i++) pg(xout[i]);
              printf("\n");
            }
          }
  }

  (void) flag; (void) lapse; (void) atpress; (void) attemp; (void) tjd_ut;
  return 0;
}
