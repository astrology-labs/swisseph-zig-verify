/* Oracle for the eclipse/occultation machinery (swecl.c).
 * Deterministic corpus, one line per case, doubles as %.17g.
 * Links the REAL swecl.c + sweph machinery; ../ephe set at start.
 *
 * Kind tokens (multi-char, lowercase namespace taken by other corpora):
 *   ew  swe_sol_eclipse_where(tjd_ut, ifl) -> ret + geopos[2] + attr[11]
 *   ow  swe_lun_occult_where(tjd_ut, ipl, ifl) -> ret + geopos[2] + attr[11]
 *   eh  swe_sol_eclipse_how(tjd_ut, ifl, geopos[3]) -> ret + attr[11]
 *   eg  swe_sol_eclipse_when_glob(tjd_start, ifl, ifltype, backward)
 *        -> ret + tret[10]
 *   og  swe_lun_occult_when_glob(tjd_start, ipl, ifl, ifltype, backward)
 *        -> ret + tret[10]
 *   el  swe_sol_eclipse_when_loc(tjd_start, ifl, geopos[3], backward)
 *        -> ret + tret[10] + attr[11]
 *   ol  swe_lun_occult_when_loc(tjd_start, ipl, ifl, geopos[3], backward)
 *        -> ret + tret[10] + attr[11]
 *   lh  swe_lun_eclipse_how(tjd_ut, ifl, geopos[3]|'n') -> ret + attr[11]
 *   lg  swe_lun_eclipse_when(tjd_start, ifl, ifltype, backward)
 *        -> ret + tret[10]
 *   ll  swe_lun_eclipse_when_loc(tjd_start, ifl, geopos[3], backward)
 *        -> ret + tret[10] + attr[11]
 * serr is appended to every line:  serr='...'
 * Compile:
 *   cc -g -O0 -ffp-contract=off -I.. oracle_ecl.c ../swecl.c sweph.o \
 *      swejpl.o swemplan.o swemmoon.o swephlib.o swedate.o swehouse.o -lm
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

static void pr_attr(double *attr, int n) {
  int i;
  for (i = 0; i < n; i++) pg(attr[i]);
}

static void pr_tret(double *tret, int n) {
  int i;
  for (i = 0; i < n; i++) pg(tret[i]);
}

int main(void) {
  char serr[AS_MAXCH];
  double geopos[3], geopos2[2], attr[30], tret[12];
  int i, retval;
  int f;

  swe_set_ephe_path("../ephe");

  /* sites for _how/_loc calls */
  double sites[][3] = {
    {13.5, 52.5, 40},    /* Berlin */
    {-74.0, 40.7, 10},   /* New York */
    {100, -5, 50},       /* Indonesia: total eclipse 2026 region */
    {0, 70, 0},          /* polar */
  };

  /* ---------- 1. solar eclipse where (fast) ---------- */
  {
    /* known eclipses 2000-2030: maxima (UT) picked from NASA lists */
    double duts[] = {2451550.3, /* 2000-01-21 lunar */
		     2451626.6, /* 2000-04-06 */
		     2451970.5, /* 2001-03-29 (was solar 2001-06-21) */
		     2452340.5, /* 2002-03 */
		     2452765.5, /* 2003-05 */
		     2453150.5, /* 2004-06 */
		     2453528.5, /* 2005-04-08 hybrid */
		     2453900.5, /* 2006-03-29 total */
		     2454310.5, /* 2007-03 */
		     2454700.5, /* 2008-02-07 annular */
		     2455055.5, /* 2009-07-22 total */
		     2455425.5, /* 2010-07-11 total */
		     2455800.5, /* 2011-06 */
		     2456200.5, /* 2012-11-13 total */
		     2456570.5, /* 2013-11-03 hybrid */
		     2456950.5, /* 2014-10 */
		     2457360.5, /* 2015-09-13 partial */
		     2457700.5, /* 2016-03-09 total */
		     2458090.5, /* 2017-08-21 total */
		     2458470.5, /* 2018-08 */
		     2458855.5, /* 2019-07-02 total */
		     2459240.5, /* 2020-12-14 total */
		     2459610.5, /* 2021-12-04 total */
		     2460010.5, /* 2023-04-20 hybrid */
		     2460370.5, /* 2024-04-08 total */
		     2460760.5, /* 2025-03-29 partial */
		     2461100.5, /* 2026-02-17 annular */
		     2461490.5, /* 2026-08-12 total */
		     2461860.5, /* 2027-08-02 total */
		     2462260.5, /* 2028-07-22 total */};
    int flags[] = {SEFLG_SWIEPH, SEFLG_MOSEPH};
    int nflags = 2;
    for (i = 0; i < 30; i++)
      for (f = 0; f < nflags; f++) {
	memset(serr, 0, sizeof(serr));
	retval = swe_sol_eclipse_where(duts[i], flags[f], geopos2, attr, serr);
	printf("ew %.17g %d -> %d", duts[i], flags[f], retval);
	pg(geopos2[0]); pg(geopos2[1]);
	pr_attr(attr, 11);
	pr_serr(serr);
	printf("'\n");
	fflush(stdout);
      }
  }

  /* ---------- 2. occultation where (planets, fast) ---------- */
  {
    double duts[] = {2451544.5, 2454000.5, 2458000.5, 2462000.5};
    int bodies[] = {SE_VENUS, SE_MARS, SE_JUPITER, SE_MERCURY};
    for (i = 0; i < 4; i++) {
      int b;
      for (b = 0; b < 4; b++) {
	memset(serr, 0, sizeof(serr));
	memset(attr, 0, sizeof(attr));
	retval = swe_lun_occult_where(duts[i], bodies[b], NULL,
				      SEFLG_SWIEPH, geopos2, attr, serr);
	printf("ow %.17g %d -> %d", duts[i], bodies[b], retval);
	pg(geopos2[0]); pg(geopos2[1]);
	pr_attr(attr, 11);
	pr_serr(serr);
	printf("'\n");
	fflush(stdout);
      }
    }
  }

  /* ---------- 3. solar eclipse how (given location) ---------- */
  {
    /* totality paths: 2017-08-21 (US), 2024-04-08 (Mexico/US),
     * 2026-08-12 (Spain/Iceland), 2027-08-02 (Egypt/Libya) */
    double duts[] = {2457986.6, 2460408.7, 2461228.7, 2461597.7};
    for (i = 0; i < 4; i++) {
      int s, f;
      for (s = 0; s < 4; s++)
	for (f = 0; f < 2; f++) {
	  int fl = f == 0 ? SEFLG_SWIEPH : SEFLG_MOSEPH;
	  geopos[0] = sites[s][0]; geopos[1] = sites[s][1]; geopos[2] = sites[s][2];
	  memset(serr, 0, sizeof(serr));
	  memset(attr, 0, sizeof(attr));
	  retval = swe_sol_eclipse_how(duts[i], fl, geopos, attr, serr);
	  printf("eh %.17g %d %.17g %.17g %.17g -> %d",
		 duts[i], fl, geopos[0], geopos[1], geopos[2], retval);
	  pr_attr(attr, 11);
	  pr_serr(serr);
	  printf("'\n");
	  fflush(stdout);
	}
    }
  }

  /* ---------- 4. lunar eclipse how ---------- */
  {
    /* known lunar eclipses: 2019-01-21 total, 2021-05-26 total,
     * 2022-11-08 total, 2025-03-14 total, 2024-09-18 partial */
    double duts[] = {2458504.9, 2459361.3, 2459891.7, 2460749.3, 2460571.8};
    int f;
    for (i = 0; i < 5; i++)
      for (f = 0; f < 2; f++) {
	int fl = f == 0 ? SEFLG_SWIEPH : SEFLG_MOSEPH;
	int s;
	for (s = 0; s < 2; s++) {
	  geopos[0] = sites[s][0]; geopos[1] = sites[s][1]; geopos[2] = sites[s][2];
	  memset(serr, 0, sizeof(serr));
	  memset(attr, 0, sizeof(attr));
	  retval = swe_lun_eclipse_how(duts[i], fl, geopos, attr, serr);
	  printf("lh %.17g %d %.17g %.17g %.17g -> %d",
		 duts[i], fl, geopos[0], geopos[1], geopos[2], retval);
	  pr_attr(attr, 11);
	  pr_serr(serr);
	  printf("'\n");
	  fflush(stdout);
	}
	/* geopos = NULL variant */
	memset(serr, 0, sizeof(serr));
	memset(attr, 0, sizeof(attr));
	retval = swe_lun_eclipse_how(duts[i], fl, NULL, attr, serr);
	printf("lh %.17g %d -> %d", duts[i], fl, retval);
	pr_attr(attr, 11);
	pr_serr(serr);
	printf("'\n");
	fflush(stdout);
      }
  }

  /* ---------- 5. solar eclipse when_glob ---------- */
  {
    double starts[] = {2457980.5, /* before 2017-08-21 total */
		       2460400.5, /* before 2024-04-08 total */
		       2461090.5, /* before 2026-02-17 annular */
		       2461580.5, /* before 2026-08-12 total */
		       2461850.5, /* before 2027-08-02 total */
		       2453520.5, /* before 2005-04-08 hybrid */
		       2460300.5}; /* before 2023-10-14 annular */
    int types[] = {0, SE_ECL_TOTAL, SE_ECL_ANNULAR, SE_ECL_PARTIAL};
    int back[] = {0, 1};
    int n, t, b;
    for (n = 0; n < 7; n++)
      for (t = 0; t < 4; t++)
	for (b = 0; b < 2; b++) {
	  memset(serr, 0, sizeof(serr));
	  memset(tret, 0, sizeof(tret));
	  retval = swe_sol_eclipse_when_glob(starts[n], SEFLG_SWIEPH, types[t],
					     tret, back[b], serr);
	  printf("eg %.17g %d %d -> %d", starts[n], types[t], back[b], retval);
	  pr_tret(tret, 10);
	  pr_serr(serr);
	  printf("'\n");
	  fflush(stdout);
	}
  }

  /* ---------- 6. lunar eclipse when ---------- */
  {
    double starts[] = {2458500.5, /* before 2019-01-21 total */
		       2459350.5, /* before 2021-05-26 total */
		       2459880.5, /* before 2022-11-08 total */
		       2460740.5, /* before 2025-03-14 total */
		       2461000.5, /* before 2025-09-07 total */
		       2455100.5}; /* before 2009-12-31 partial */
    int types[] = {0, SE_ECL_TOTAL, SE_ECL_PENUMBRAL};
    int b;
    int n, t;
    for (n = 0; n < 6; n++)
      for (t = 0; t < 3; t++)
	for (b = 0; b < 2; b++) {
	  memset(serr, 0, sizeof(serr));
	  memset(tret, 0, sizeof(tret));
	  retval = swe_lun_eclipse_when(starts[n], SEFLG_SWIEPH, types[t],
					tret, b, serr);
	  printf("lg %.17g %d %d -> %d", starts[n], types[t], b, retval);
	  pr_tret(tret, 10);
	  pr_serr(serr);
	  printf("'\n");
	  fflush(stdout);
	}
  }

  /* ---------- 7. solar eclipse when_loc ---------- */
  {
    double starts[] = {2457980.5, /* 2017-08-21 at US site */
		       2460400.5, /* 2024-04-08 */
		       2461580.5, /* 2026-08-12 */
		       2461850.5}; /* 2027-08-02 */
    int s;
    for (i = 0; i < 4; i++)
      for (s = 0; s < 4; s++) {
	geopos[0] = sites[s][0]; geopos[1] = sites[s][1]; geopos[2] = sites[s][2];
	memset(serr, 0, sizeof(serr));
	memset(tret, 0, sizeof(tret));
	memset(attr, 0, sizeof(attr));
	retval = swe_sol_eclipse_when_loc(starts[i], SEFLG_SWIEPH, geopos,
					  tret, attr, 0, serr);
	printf("el %.17g %d %.17g %.17g %.17g 0 -> %d",
	       starts[i], SEFLG_SWIEPH, geopos[0], geopos[1], geopos[2],
	       retval);
	pr_tret(tret, 10);
	pr_attr(attr, 11);
	pr_serr(serr);
	printf("'\n");
	fflush(stdout);
      }
  }

  /* ---------- 8. lunar eclipse when_loc ---------- */
  {
    double starts[] = {2458500.5, /* 2019-01-21 at US site */
		       2459880.5, /* 2022-11-08 */
		       2460740.5}; /* 2025-03-14 */
    int s;
    for (i = 0; i < 3; i++)
      for (s = 0; s < 4; s++) {
	geopos[0] = sites[s][0]; geopos[1] = sites[s][1]; geopos[2] = sites[s][2];
	memset(serr, 0, sizeof(serr));
	memset(tret, 0, sizeof(tret));
	memset(attr, 0, sizeof(attr));
	retval = swe_lun_eclipse_when_loc(starts[i], SEFLG_SWIEPH, geopos,
					  tret, attr, 0, serr);
	printf("ll %.17g %d %.17g %.17g %.17g 0 -> %d",
	       starts[i], SEFLG_SWIEPH, geopos[0], geopos[1], geopos[2],
	       retval);
	pr_tret(tret, 10);
	pr_attr(attr, 11);
	pr_serr(serr);
	printf("'\n");
	fflush(stdout);
      }
  }

  /* ---------- 9. occultation when_glob (planets) ---------- */
  {
    /* 2019-11-11 Mercury transit; Venus/Jupiter/Mars conjunctions with moon */
    double starts[] = {2458790.5, /* 2019-11-11 Mercury transit */
		       2451544.5, /* 2000 epoch */
		       2459000.5, /* 2020 epoch */
		       2462000.5}; /* 2028 epoch */
    int bodies[] = {SE_MERCURY, SE_VENUS, SE_MARS, SE_JUPITER};
    int n, b;
    for (n = 0; n < 4; n++)
      for (b = 0; b < 4; b++) {
	memset(serr, 0, sizeof(serr));
	memset(tret, 0, sizeof(tret));
	retval = swe_lun_occult_when_glob(starts[n], bodies[b], NULL,
					  SEFLG_SWIEPH, 0, tret, 0, serr);
	printf("og %.17g %d 0 -> %d", starts[n], bodies[b], retval);
	pr_tret(tret, 10);
	pr_serr(serr);
	printf("'\n");
	fflush(stdout);
      }
  }

  /* ---------- 10. occultation when_loc (planets) ---------- */
  {
    double starts[] = {2458790.5, 2451544.5};
    int bodies[] = {SE_MERCURY, SE_VENUS};
    int s;
    int n, b;
    for (n = 0; n < 2; n++)
      for (b = 0; b < 2; b++)
	for (s = 0; s < 2; s++) {
	  geopos[0] = sites[s][0]; geopos[1] = sites[s][1]; geopos[2] = sites[s][2];
	  memset(serr, 0, sizeof(serr));
	  memset(tret, 0, sizeof(tret));
	  memset(attr, 0, sizeof(attr));
	  retval = swe_lun_occult_when_loc(starts[n], bodies[b], NULL,
					   SEFLG_SWIEPH, geopos, tret, attr,
					   0, serr);
	  printf("ol %.17g %d %.17g %.17g %.17g 0 -> %d",
		 starts[n], bodies[b], geopos[0], geopos[1], geopos[2],
		 retval);
	  pr_tret(tret, 10);
	  pr_attr(attr, 11);
	  pr_serr(serr);
	  printf("'\n");
	  fflush(stdout);
	}
  }

  return 0;
}
