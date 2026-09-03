/* C oracle for the fictitious-planet machinery differential testing.
 * Runs the ORIGINAL C code (swemplan.c read_elements_file /
 * swi_osc_el_plan / swi_get_fict_name + the full swe_calc pipeline) over a
 * deterministic corpus. One line per case, doubles as %.17g.
 *
 * swemplan.c is #included (not linked as .o) to reach the static functions
 * read_elements_file / check_t_terms; sweph.o provides `swed` and
 * swi_fopen; swemplan.o must NOT be linked (symbols come from here).
 *
 * Kind tokens (lowercase namespace; registered in difftest.zig router and
 * src/fictdifftest.zig checker):
 *   u <ipl> <tjd_ut> <iflag> -> <retflag> xx[6] 'serr'   swe_calc_ut
 *   c <ipl> -> '<name>'                                  swe_get_planet_name
 *   d <ipl> <tjd> <mode> -> <retc> [8 elems] <fict_ifl> 'pname' 'serr'
 *           read_elements_file; mode 0 = full elements (serr filled),
 *           mode 1 = name-only via swi_get_fict_name (no serr)
 *   s <ipl> <tjd> -> <retc> xp[6] 'serr'                 swi_osc_el_plan direct
 *   t ephe <path>              swe_set_ephe_path (state change)
 *   t sid <mode> <t0> <ayan>   swe_set_sid_mode (state change)
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "swephexp.h"
#include "swephlib.h"

/* swemplan.c includes the UNGUARDED sweph.h (statics like pla_diam), so
 * it must be included exactly once and sweph.h must NOT be included here. */
#include "../swemplan.c"

static void pr_serr(const char *serr) {
  const char *p;
  printf(" serr='");
  for (p = serr; *p; p++) {
    if (*p == '\n') printf("\\n");
    else putchar(*p);
  }
}

/* deterministic synthetic earth/sun for direct swi_osc_el_plan calls */
static const double xearth_c[6] = { -0.2, 0.9, 0.397, 1.1e-5, -2.2e-5, 3.3e-6 };
static const double xsun_c[6] = { 0.011, -0.022, 0.005, 1.7e-7, 2.3e-8, -1.9e-8 };

static void emit_calc(int ipl, double tjd_ut, int32 ifl) {
  int i, retflag;
  double xx[6];
  char serr[AS_MAXCH];
  memset(xx, 0, sizeof(xx));
  memset(serr, 0, sizeof(serr));
  retflag = swe_calc_ut(tjd_ut, ipl, ifl, xx, serr);
  printf("u %d %.17g %d -> %d", ipl, tjd_ut, (int) ifl, retflag);
  for (i = 0; i < 6; i++) printf(" %.17g", xx[i]);
  pr_serr(serr);
  printf("'\n");
}

static void emit_name(int ipl) {
  char s[AS_MAXCH], *p;
  memset(s, 0, sizeof(s));
  swe_get_planet_name(ipl, s);
  printf("c %d -> '", ipl);
  for (p = s; *p; p++) {
    if (*p == '\n') printf("\\n");
    else putchar(*p);
  }
  printf("'\n");
}

static void emit_elems(int ipl, double tjd, int mode) {
  int retc;
  double tjd0, tequ, mano, sema, ecce, parg, node, incl;
  int32 fict_ifl;
  char pname[AS_MAXCH], serr[AS_MAXCH];
  const char *p;
  if (mode == 0) {
    memset(&tjd0, 0, sizeof(tjd0));
    memset(&tequ, 0, sizeof(tequ));
    memset(&mano, 0, sizeof(mano));
    memset(&sema, 0, sizeof(sema));
    memset(&ecce, 0, sizeof(ecce));
    memset(&parg, 0, sizeof(parg));
    memset(&node, 0, sizeof(node));
    memset(&incl, 0, sizeof(incl));
    fict_ifl = 0;
    memset(serr, 0, sizeof(serr));
    retc = read_elements_file(ipl, tjd, &tjd0, &tequ, &mano, &sema, &ecce,
        &parg, &node, &incl, NULL, &fict_ifl, serr);
    printf("d %d %.17g %d -> %d", ipl, tjd, mode, retc);
    if (retc == OK) {
      printf(" %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %d",
          tjd0, tequ, mano, sema, ecce, parg, node, incl, (int) fict_ifl);
    }
    pr_serr(serr);
    printf("'\n");
  } else {
    memset(pname, 0, sizeof(pname));
    swi_get_fict_name(ipl, pname);
    printf("d %d %.17g %d -> '", ipl, tjd, mode);
    for (p = pname; *p; p++) {
      if (*p == '\n') printf("\\n");
      else putchar(*p);
    }
    printf("'\n");
  }
}

static void emit_osc(int ipl, double tjd) {
  int retc, i;
  double xp[6];
  char serr[AS_MAXCH];
  memset(xp, 0, sizeof(xp));
  memset(serr, 0, sizeof(serr));
  retc = swi_osc_el_plan(tjd, xp, ipl, SEI_ANYBODY, (double *) xearth_c, (double *) xsun_c, serr);
  printf("s %d %.17g -> %d", ipl, tjd, retc);
  for (i = 0; i < 6; i++) printf(" %.17g", xp[i]);
  pr_serr(serr);
  printf("'\n");
}

static void write_fixture(const char *name, const char *content) {
  char path[512];
  FILE *fp;
  snprintf(path, sizeof(path), "fict_fixtures/%s", name);
  fp = fopen(path, "w");
  if (fp == NULL) { fprintf(stderr, "cannot write %s\n", path); exit(1); }
  fputs(content, fp);
  fclose(fp);
}

int main(void) {
  int i, ii;
  double tjd_ut;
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
    SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_EQUATORIAL,
    SEFLG_SWIEPH | SEFLG_TRUEPOS,
    SEFLG_SWIEPH | SEFLG_HELCTR,
    SEFLG_SWIEPH | SEFLG_BARYCTR,
  };
  /* dates spanning epochs and T-term ranges; the last two are outside the
   * Moshier planet range (main_planet(SEI_EARTH) ERR path) */
  static const double dates[] = {
    J2000, 2415020.0, 2431456.5, 2368547.66, 1856113.380954,
    2200000.5, 2550000.5, 2750000.5,
    3000000.5, 500000.5,
  };
  static const double osc_dates[] = {
    J1900, J2000, 2368547.66, 2431456.5, 1856113.380954, 2374696.5,
    2395662.5, 2425977.5, 1900000.0, 2500000.0, 1000000.0, 2780000.0,
  };

  /* fixture files for the parse-error paths (read by C and Zig alike) */
  mkdir("fict_fixtures", 0755);
  write_fixture("seorbel.txt",
      "# fixture: invalid epoch\n"
      "junk, J2000, 10.0, 20.0, 0.1, 0, 0, 0, BadEpoch\n");
  write_fixture("bad_equinox.txt",
      "# fixture: invalid equinox\n"
      "J2000, junque, 10.0, 20.0, 0.1, 0, 0, 0, BadEquinox\n");
  write_fixture("bad_sema.txt",
      "# fixture: semi-axis <= 0\n"
      "J2000, J2000, 10.0, -5, 0.1, 0, 0, 0, NegSema\n");
  write_fixture("bad_ecce.txt",
      "# fixture: eccentricity >= 1\n"
      "J2000, J2000, 10.0, 20.0, 1.5, 0, 0, 0, HyperEcce\n");
  write_fixture("bad_ecce2.txt",
      "# fixture: eccentricity < 0\n"
      "J2000, J2000, 10.0, 20.0, -0.5, 0, 0, 0, NegEcce\n");
  write_fixture("short_row.txt",
      "# fixture: fewer than nine elements\n"
      "J2000, J2000, 10.0, 20.0\n");
  write_fixture("geo_row.txt",
      "# fixture: valid geocentric body with T terms\n"
      "J2000,JDATE, 242.2205555 + 5143.5418158 * T, 0.05280098949, 0.0, 0.0, 0.0, 0.0, FixtureGeo, geo\n");
  write_fixture("tterms.txt",
      "# fixture: T terms in several elements\n"
      "J1900,JDATE, 252.8987988 + 707550.7341 * T, 0.13744, 0.019, 322.212069+1670.056*T, 47.787931-1670.056*T, 7.5, FixtureT\n");

  /* real ephemeris path */
  swe_set_ephe_path("../ephe");
  printf("t ephe ../ephe\n");

  /* 1. swe_calc_ut over all 30 file bodies x flags x dates */
  for (ii = 0; ii < (int)(sizeof(dates)/sizeof(dates[0])); ii++) {
    tjd_ut = dates[ii];
    for (i = 40; i <= 69; i++) {
      int fl;
      for (fl = 0; fl < (int)(sizeof(iflags)/sizeof(iflags[0])); fl++)
        emit_calc(i, tjd_ut, iflags[fl]);
    }
  }
  /* not-found bodies (beyond the 30 file rows) */
  for (i = 70; i <= 75; i++)
    emit_calc(i, J2000, SEFLG_MOSEPH);
  /* names for all fictitious numbers */
  for (i = 40; i <= 75; i++)
    emit_name(i);

  /* 2. direct elements (mode 0) and names (mode 1) from the real file */
  {
    static const double ddates[] = { J2000, 2415020.0, 2700000.0, 1900000.0 };
    int dd, ipl;
    for (dd = 0; dd < (int)(sizeof(ddates)/sizeof(ddates[0])); dd++)
      for (ipl = 0; ipl <= 35; ipl++)
        emit_elems(ipl, ddates[dd], 0);
    for (ipl = 0; ipl <= 35; ipl++)
      emit_elems(ipl, 0, 1);
  }

  /* 3. direct swi_osc_el_plan (scratch xp, synthetic earth/sun) */
  for (i = 0; i <= 35; i++) {
    int dd;
    for (dd = 0; dd < (int)(sizeof(osc_dates)/sizeof(osc_dates[0])); dd++)
      emit_osc(i, osc_dates[dd]);
  }

  /* 4. sidereal model mutation: gates the live-model reads inside
   * swi_osc_el_plan (swi_epsiln/swi_precess) and app_pos_etc_plan_osc */
  swe_set_sid_mode(0 | SE_SIDBIT_PREC_ORIG, 0, 0);
  printf("t sid %d %.17g %.17g\n", 0 | SE_SIDBIT_PREC_ORIG, 0.0, 0.0);
  for (i = 40; i <= 54; i++)
    emit_calc(i, J2000, SEFLG_MOSEPH | SEFLG_SIDEREAL);
  for (i = 40; i <= 54; i++)
    emit_calc(i, J2000, SEFLG_MOSEPH | SEFLG_SIDEREAL | SEFLG_SPEED);
  swe_set_sid_mode(1 | SE_SIDBIT_PREC_ORIG, 0, 0);
  printf("t sid %d %.17g %.17g\n", 1 | SE_SIDBIT_PREC_ORIG, 0.0, 0.0);
  for (i = 40; i <= 54; i++)
    emit_calc(i, J2000, SEFLG_SWIEPH | SEFLG_SIDEREAL | SEFLG_SPEED | SEFLG_EQUATORIAL);

  /* 5. topocentric fictitious bodies */
  swe_set_topo(13.0408, 52.3186, 40.0);
  printf("t topo 13.0408 52.3186 40.0\n");
  for (i = 40; i <= 45; i++)
    emit_calc(i, J2000, SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_TOPOCTR);

  /* 6. builtin elements: ephepath without seorbel.txt */
  swe_set_ephe_path("./fict_empty");
  printf("t ephe ./fict_empty\n");
  {
    static const double ddates[] = { J2000, 2415020.0, 2700000.0 };
    int dd, ipl;
    for (i = 40; i <= 60; i++)
      emit_calc(i, J2000, SEFLG_MOSEPH);
    for (i = 40; i <= 60; i++)
      emit_name(i);
    for (dd = 0; dd < (int)(sizeof(ddates)/sizeof(ddates[0])); dd++)
      for (ipl = 0; ipl <= 20; ipl++)
        emit_elems(ipl, ddates[dd], 0);
    for (ipl = 0; ipl <= 20; ipl++)
      emit_elems(ipl, 0, 1);
    for (i = 0; i <= 20; i++)
      emit_osc(i, J2000);
  }

  /* 7. parse-error fixtures: each bad file yields its exact serr */
  {
    static const char *fixtures[] = {
      "fict_fixtures",           /* seorbel.txt: invalid epoch */
      "fict_fixtures/bad_equinox.txt",
      "fict_fixtures/bad_sema.txt",
      "fict_fixtures/bad_ecce.txt",
      "fict_fixtures/bad_ecce2.txt",
      "fict_fixtures/short_row.txt",
      "fict_fixtures/geo_row.txt",
      "fict_fixtures/tterms.txt",
    };
    int f;
    for (f = 0; f < (int)(sizeof(fixtures)/sizeof(fixtures[0])); f++) {
      swe_set_ephe_path(fixtures[f]);
      printf("t ephe %s\n", fixtures[f]);
      for (i = 40; i <= 41; i++)
        emit_calc(i, J2000, SEFLG_MOSEPH);
      emit_name(40);
      emit_elems(0, J2000, 0);
      emit_elems(0, 0, 1);
      emit_osc(0, J2000);
      emit_osc(0, 2500000.0);
    }
  }

  return 0;
}
