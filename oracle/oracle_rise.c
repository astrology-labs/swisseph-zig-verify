/* Oracle for swe_rise_trans / swe_rise_trans_true_hor (planets + stars).
 * Deterministic corpus, one line per case, doubles as %.17g.
 * Links the REAL swecl.c + sweph machinery; ../ephe set at start.
 * Kind tokens:
 *   i  swe_rise_trans(tjd_ut, ipl, starname, epheflag, rsmi, geopos,
 *                     atpress, attemp) -> retval + tret + serr
 *   y  swe_rise_trans_true_hor(..., horhgt) -> retval + tret + serr
 *      (starname: '-' = NULL/empty, otherwise a quoted 'name')
 * Compile:
 *   cc -g -O0 -ffp-contract=off -I.. oracle_rise.c swecl.o sweph.o swejpl.o \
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
  /* no closing quote: main prints it before the newline */
}

static void pg(double x) { printf(" %.17g", x); }

static void run_case(int truehor, double tjd_ut, int ipl, const char *star,
		     int epheflag, int rsmi, double *geopos,
		     double atpress, double attemp, double horhgt)
{
  char serr[AS_MAXCH];
  double tret = 0;
  int retc;
  char starnambuf[AS_MAXCH];
  char *starname = NULL;
  if (strcmp(star, "-") != 0) {
    strcpy(starnambuf, star);
    starname = starnambuf;
  }
  memset(serr, 0, sizeof(serr));
  if (truehor)
    retc = swe_rise_trans_true_hor(tjd_ut, ipl, starname, epheflag, rsmi,
				   geopos, atpress, attemp, horhgt,
				   &tret, serr);
  else
    retc = swe_rise_trans(tjd_ut, ipl, starname, epheflag, rsmi,
			  geopos, atpress, attemp, &tret, serr);
  printf("%c %d %.17g %d %d '%s' %.17g %.17g %.17g %.17g %.17g",
	 truehor ? 'k' : 'i',
	 ipl, tjd_ut, epheflag, rsmi, star,
	 geopos[0], geopos[1], geopos[2], atpress, attemp);
  if (truehor) printf(" %.17g", horhgt);
  printf(" -> %d", retc);
  pg(tret);
  pr_serr(serr);
  printf("'\n");
}

int main(void) {
  double geopos[3];
  swe_set_ephe_path("../ephe");

  /* sites: mid-latitude, southern, polar (circumpolar -> -2), equator,
   * high altitude */
  double sites[][3] = {
    {13.5, 52.5, 40}, {-74.0, 40.7, 10}, {0, 70, 0},
    {0, 0, 0}, {180, -33.9, 1200}, {-100, 65, 300},
  };
  /* dates: seasons 2000 + 2026, plus a 1900 date */
  double duts[] = {2451544.5, 2451560.5, 2451590.5, 2451620.5,
                   2461000.5, 2415020.0};
  int bodies[] = {SE_SUN, SE_MOON, SE_MERCURY, SE_VENUS, SE_MARS,
                  SE_JUPITER, SE_SATURN, SE_TRUE_NODE};
  int rsmis[] = {SE_CALC_RISE, SE_CALC_SET,
                 SE_CALC_RISE | SE_BIT_DISC_CENTER,
                 SE_CALC_RISE | SE_BIT_DISC_BOTTOM,
                 SE_CALC_MTRANSIT, SE_CALC_ITRANSIT,
                 SE_CALC_RISE | SE_BIT_NO_REFRACTION,
                 SE_CALC_RISE | SE_BIT_GEOCTR_NO_ECL_LAT,
                 SE_CALC_RISE | SE_BIT_HINDU_RISING,
                 SE_CALC_RISE | SE_BIT_FIXED_DISC_SIZE,
                 SE_CALC_RISE | SE_BIT_FORCE_SLOW_METHOD,
                 SE_CALC_SET | SE_BIT_FORCE_SLOW_METHOD};
  int stars[] = {SE_SUN};  /* marker; star cases handled below */
  int epheflags[] = {SEFLG_SWIEPH, SEFLG_MOSEPH};

  /* planets: site x date x body x rsmi (epheflag SWIEPH only, plus a
   * MOSEPH sample) */
  int s, d, b, r, e;
  for (s = 0; s < 6; s++)
    for (d = 0; d < 6; d++)
      for (b = 0; b < 8; b++)
	for (r = 0; r < 12; r++) {
	  e = (r == 0) ? 1 : 0;  /* one MOSEPH sample per body */
	  geopos[0] = sites[s][0];
	  geopos[1] = sites[s][1];
	  geopos[2] = sites[s][2];
	  run_case(0, duts[d], bodies[b], "-", epheflags[e], rsmis[r],
		   geopos, 1013.25, 10, 0);
	}

  /* true_hor: subset with explicit horizon heights incl. dip (-100) */
  double horhgts[] = {0, 5, -100};
  for (s = 0; s < 6; s++)
    for (d = 0; d < 6; d++)
      for (b = 0; b < 4; b++)
	for (r = 0; r < 12; r++)
	  for (int hh = 0; hh < 3; hh++) {
	    geopos[0] = sites[s][0];
	    geopos[1] = sites[s][1];
	    geopos[2] = sites[s][2];
	    run_case(1, duts[d], bodies[b], "-", SEFLG_SWIEPH, rsmis[r],
		     geopos, 0, 10, horhgts[hh]);
	  }

  /* twilight variants (sun only, true_hor path via twilight bits) */
  int twis[] = {SE_CALC_SET | SE_BIT_CIVIL_TWILIGHT,
                SE_CALC_RISE | SE_BIT_NAUTIC_TWILIGHT,
                SE_CALC_RISE | SE_BIT_ASTRO_TWILIGHT};
  for (s = 0; s < 6; s++)
    for (d = 0; d < 6; d++)
      for (r = 0; r < 3; r++) {
	geopos[0] = sites[s][0];
	geopos[1] = sites[s][1];
	geopos[2] = sites[s][2];
	run_case(0, duts[d], SE_SUN, "-", SEFLG_SWIEPH, twis[r],
		 geopos, 1013.25, 10, 0);
      }

  /* fixed stars: rise/set/transit via true_hor (fast path excluded) */
  const char *starnames[] = {"Sirius", "Aldebaran", "Regulus",
			     "AlderaanX", /* missing star -> ERR */
			     "svarog,%s"};
  for (s = 0; s < 4; s++)
    for (d = 0; d < 6; d++)
      for (r = 0; r < 6; r++) {
	geopos[0] = sites[s][0];
	geopos[1] = sites[s][1];
	geopos[2] = sites[s][2];
	run_case(0, duts[d], SE_SUN, starnames[s], SEFLG_SWIEPH, rsmis[r],
		 geopos, 1013.25, 10, 0);
      }

  /* error case: geoalt out of range */
  {
    geopos[0] = 13.5; geopos[1] = 52.5; geopos[2] = 30000;
    run_case(0, 2451544.5, SE_SUN, "-", SEFLG_SWIEPH, SE_CALC_RISE,
	     geopos, 1013.25, 10, 0);
    geopos[2] = -600;
    run_case(0, 2451544.5, SE_SUN, "-", SEFLG_SWIEPH, SE_CALC_RISE,
	     geopos, 1013.25, 10, 0);
  }
  (void) stars;
  return 0;
}
