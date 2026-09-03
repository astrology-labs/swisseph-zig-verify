/* C oracle for the sidereal machinery (ayanamshas + SEFLG_SIDEREAL).
 * Kinds:
 *   L <sidmode> <t0> <ayan_t0>          swe_set_sid_mode (state change)
 *   S <tjd_et> <iflag> -> <ret> <daya>  swe_get_ayanamsa_ex
 *   Q <tjd_ut> <iflag> -> <ret> <daya>  swe_get_ayanamsa_ex_ut
 *   U ...                               swe_calc_ut (same as swecalc corpus)
 *
 * Star/galactic-based ayanamshas (SIDM 17, 27-33, 35, 36, 39, 40) are
 * excluded: they call swe_fixstar, which is deferred (see plan).
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "swephexp.h"
#include "sweph.h"
#include "swephlib.h"

struct swe_data swed;

static const int32 sidmodes[] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
  18, 19, 20, 21, 22, 23, 24, 25, 26, 34, 37, 38, 41, 42, 43, 44, 45, 46,
};

static void pr_serr(const char *serr) {
  const char *p;
  printf(" serr='");
  for (p = serr; *p; p++) {
    if (*p == '\n') printf("\\n");
    else putchar(*p);
  }
}

static void gen_aya_kind(char kind, int32 iflag) {
  static const double dates[] = {
    626000.2, 640000.2, 1000000.2, 1500000.2, 2000000.2,
    2400000.2, 2415020.0, 2433282.42345905, 2451545.0,
    2460000.2, 2500000.2, 2600000.2, 2700000.2, 2817000.8,
  };
  int d;
  double daya;
  int32 retflag;
  char serr[AS_MAXCH];
  for (d = 0; d < (int)(sizeof(dates)/sizeof(dates[0])); d++) {
    memset(&daya, 0, sizeof(daya));
    memset(serr, 0, sizeof(serr));
    if (kind == 'S') {
      retflag = swe_get_ayanamsa_ex(dates[d], iflag, &daya, serr);
    } else {
      retflag = swe_get_ayanamsa_ex_ut(dates[d], iflag, &daya, serr);
    }
    printf("%c %.17g %d -> %d %.17g", kind, dates[d], (int) iflag, retflag, daya);
    pr_serr(serr);
    printf("'\n");
  }
}

int main(void) {
  int m, fl;
  int32 mode;
  /* ephemeris file path (real SWIEPH files) */
  swe_set_ephe_path("../ephe");

  /****************************************************
   * Part A: predefined ayanamshas, S/Q over flags    *
   ****************************************************/
  static const int32 aya_iflags[] = {
    0,
    SEFLG_NONUT,
    SEFLG_SPEED,
    SEFLG_J2000,
    SEFLG_MOSEPH,
    SEFLG_SWIEPH,
    SEFLG_SWIEPH | SEFLG_NONUT,
  };
  for (m = 0; m < (int)(sizeof(sidmodes)/sizeof(sidmodes[0])); m++) {
    mode = sidmodes[m];
    swe_set_sid_mode(mode, 0, 0);
    printf("L %d %.17g %.17g\n", (int) mode, 0.0, 0.0);
    for (fl = 0; fl < (int)(sizeof(aya_iflags)/sizeof(aya_iflags[0])); fl++) {
      gen_aya_kind('S', aya_iflags[fl]);
      gen_aya_kind('Q', aya_iflags[fl]);
    }
  }

  /****************************************************
   * Part B: USER modes (plain, USER_UT, ECL_T0,      *
   * SSY_PLANE, ECL_DATE, PREC_ORIG)                  *
   ****************************************************/
  {
    static const int32 usermodes[] = {
      SE_SIDM_USER,
      SE_SIDM_USER | SE_SIDBIT_USER_UT,
      SE_SIDM_USER | SE_SIDBIT_ECL_T0,
      SE_SIDM_USER | SE_SIDBIT_SSY_PLANE,
      SE_SIDM_USER | SE_SIDBIT_ECL_DATE,
      SE_SIDM_USER | SE_SIDBIT_NO_PREC_OFFSET,
    };
    static const double t0s[] = { 1721057.5, 2433282.42345905, 1903396.8128654 };
    static const double ayans[] = { 0.0, 24.042044444, -3.2 };
    int u, t;
    for (u = 0; u < (int)(sizeof(usermodes)/sizeof(usermodes[0])); u++) {
      for (t = 0; t < (int)(sizeof(t0s)/sizeof(t0s[0])); t++) {
	mode = usermodes[u];
	swe_set_sid_mode(mode, t0s[t], ayans[t]);
	printf("L %d %.17g %.17g\n", (int) mode, t0s[t], ayans[t]);
	for (fl = 0; fl < (int)(sizeof(aya_iflags)/sizeof(aya_iflags[0])); fl++) {
	  gen_aya_kind('S', aya_iflags[fl]);
	  gen_aya_kind('Q', aya_iflags[fl]);
	}
      }
    }
  }

  /****************************************************
   * Part C: predefined modes with PREC_ORIG /        *
   * ECL_DATE bits (modes 0, 1, 43 have prec_offset)  *
   ****************************************************/
  {
    static const int32 bitmodes[] = {
      0 | SE_SIDBIT_PREC_ORIG,
      1 | SE_SIDBIT_PREC_ORIG,
      43 | SE_SIDBIT_PREC_ORIG,
      0 | SE_SIDBIT_ECL_DATE,
      9 | SE_SIDBIT_ECL_DATE,   /* t0_is_UT + ECL_DATE */
      21 | SE_SIDBIT_ECL_DATE,
      0 | SE_SIDBIT_PREC_ORIG | SE_SIDBIT_NO_PREC_OFFSET,
    };
    int b;
    for (b = 0; b < (int)(sizeof(bitmodes)/sizeof(bitmodes[0])); b++) {
      mode = bitmodes[b];
      swe_set_sid_mode(mode, 0, 0);
      printf("L %d %.17g %.17g\n", (int) mode, 0.0, 0.0);
      for (fl = 0; fl < (int)(sizeof(aya_iflags)/sizeof(aya_iflags[0])); fl++) {
	gen_aya_kind('S', aya_iflags[fl]);
	gen_aya_kind('Q', aya_iflags[fl]);
      }
    }
  }

  /****************************************************
   * Part D: swe_calc_ut with SEFLG_SIDEREAL          *
   ****************************************************/
  {
    static const int ipls[] = {SE_SUN, SE_MOON, SE_MERCURY, SE_JUPITER,
      SE_PLUTO, SE_MEAN_NODE, SE_MEAN_APOG, SE_TRUE_NODE, SE_OSCU_APOG};
    static const int32 calc_modes[] = {
      0,      /* traditional */
      1,      /* Lahiri */
      6,      /* Djwhal Khul */
      9,      /* Babylonian Kugler 1 (t0_is_UT) */
      18,     /* J2000 -> ECL_T0 */
      20,     /* B1950 -> ECL_T0 */
      34,     /* GALALIGN_MARDYKS -> ECL_T0 */
      21,     /* Suryasiddhanta */
      SE_SIDM_USER | SE_SIDBIT_SSY_PLANE,
      SE_SIDM_USER | SE_SIDBIT_ECL_T0,
      SE_SIDM_USER | SE_SIDBIT_ECL_DATE,
      0 | SE_SIDBIT_PREC_ORIG,
    };
    static const int32 calc_iflags[] = {
      SEFLG_MOSEPH,
      SEFLG_MOSEPH | SEFLG_SPEED,
      SEFLG_MOSEPH | SEFLG_SPEED | SEFLG_EQUATORIAL,
      SEFLG_MOSEPH | SEFLG_J2000,
      SEFLG_MOSEPH | SEFLG_NONUT,
      SEFLG_MOSEPH | SEFLG_TRUEPOS,
      SEFLG_SWIEPH,
      SEFLG_SWIEPH | SEFLG_SPEED,
      SEFLG_SWIEPH | SEFLG_SPEED3,
      SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_EQUATORIAL,
      SEFLG_SWIEPH | SEFLG_J2000,
      SEFLG_SWIEPH | SEFLG_NONUT,
    };
    static const double dates[] = {
      626000.2, 1500000.2, 2000000.2, 2433282.42345905,
      2451545.0, 2460000.2, 2700000.2,
    };
    int ii, k, d, i, retflag;
    double tjd_ut, xx[6];
    char serr[AS_MAXCH];
    for (k = 0; k < (int)(sizeof(calc_modes)/sizeof(calc_modes[0])); k++) {
      mode = calc_modes[k];
      swe_set_sid_mode(mode, 0, 0);
      printf("L %d %.17g %.17g\n", (int) mode, 0.0, 0.0);
      for (d = 0; d < (int)(sizeof(dates)/sizeof(dates[0])); d++) {
	tjd_ut = dates[d];
	for (ii = 0; ii < (int)(sizeof(ipls)/sizeof(ipls[0])); ii++) {
	  for (fl = 0; fl < (int)(sizeof(calc_iflags)/sizeof(calc_iflags[0])); fl++) {
	    memset(xx, 0, sizeof(xx));
	    memset(serr, 0, sizeof(serr));
	    retflag = swe_calc_ut(tjd_ut, ipls[ii], SEFLG_SIDEREAL | calc_iflags[fl], xx, serr);
	    printf("U %d %.17g %d -> %d", ipls[ii], tjd_ut, (int)(SEFLG_SIDEREAL | calc_iflags[fl]), retflag);
	    for (i = 0; i < 6; i++) printf(" %.17g", xx[i]);
	    pr_serr(serr);
	    printf("'\n");
	  }
	}
      }
    }
  }
  return 0;
}
