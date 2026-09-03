/* C oracle for fixed stars (swe_fixstar2 / swe_fixstar / mag + star-based
 * ayanamshas).
 * Kinds:
 *   x <star> <tjd_et> <iflag> -> <ret> <vals> <starout>  swe_fixstar2
 *   y <star> -> <ret> <mag> <starout> <vals>             swe_fixstar2_mag
 *   z <star> <tjd_et> <iflag> -> <ret> <vals> <starout>  swe_fixstar (old)
 *   S/Q/L/v/n/j as elsewhere (sidereal enablement for star ayanamshas)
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

static void one_x(double tjd_ut, int ipl, int32 iflag);
static const int32 xflags[] = {
  0, SEFLG_MOSEPH, SEFLG_SWIEPH, SEFLG_JPLEPH,
  SEFLG_SWIEPH | SEFLG_SPEED,
  SEFLG_SWIEPH | SEFLG_EQUATORIAL,
  SEFLG_SWIEPH | SEFLG_J2000,
  SEFLG_SWIEPH | SEFLG_NONUT,
  SEFLG_SWIEPH | SEFLG_TRUEPOS,
  SEFLG_SWIEPH | SEFLG_NOABERR,
  SEFLG_SWIEPH | SEFLG_HELCTR,
  SEFLG_SWIEPH | SEFLG_BARYCTR,
  SEFLG_SWIEPH | SEFLG_SIDEREAL,
  SEFLG_MOSEPH | SEFLG_TRUEPOS,
};

int main(void) {
  double xx[6], mag;
  char star[AS_MAXCH], serr[AS_MAXCH];
  int retflag;
  int i, ii, fl, d;
  static const char *stars[] = {
    "Spica", "spica", ",alVir", "sirius", "Sirius", ",alCMa",
    "aldebaran,alTau", "Aldebaran", "1", "2", "3", "10", "100",
    "sir%", "Achernar", "alPsc", "Boulder",   /* Boulder = nonexistent */
  };
  static const double dates[] = {
    2451545.0, 2433282.42345905, 2400000.2, 2460000.2, 2000000.2,
  };
  /* ephemeris path + JPL (fixstar uses main_planet_bary for parallax) */
  swe_set_ephe_path("../ephe");
  swe_set_jpl_file("../ephe/de406.eph");
  printf("j ../ephe/de406.eph\n");

  /*************** swe_fixstar2 over stars/dates/flags ***************/
  for (ii = 0; ii < (int)(sizeof(stars)/sizeof(stars[0])); ii++) {
    for (d = 0; d < (int)(sizeof(dates)/sizeof(dates[0])); d++) {
      for (fl = 0; fl < (int)(sizeof(xflags)/sizeof(xflags[0])); fl++) {
	memset(xx, 0, sizeof(xx));
	memset(serr, 0, sizeof(serr));
	strcpy(star, stars[ii]);
	retflag = swe_fixstar2(star, dates[d], xflags[fl], xx, serr);
	printf("x '%s' %.17g %d -> %d", stars[ii], dates[d], (int) xflags[fl], retflag);
	for (i = 0; i < 6; i++) printf(" %.17g", xx[i]);
	printf(" '%s'", star);
	pr_serr(serr);
	printf("'\n");
      }
    }
  }
  /*************** swe_fixstar2_mag ***************/
  for (ii = 0; ii < (int)(sizeof(stars)/sizeof(stars[0])); ii++) {
    memset(&mag, 0, sizeof(mag));
    memset(serr, 0, sizeof(serr));
    strcpy(star, stars[ii]);
    retflag = swe_fixstar2_mag(star, &mag, serr);
    printf("y '%s' -> %d %.17g '%s'", stars[ii], retflag, mag, star);
    pr_serr(serr);
    printf("'\n");
  }
  /*************** old swe_fixstar path ***************/
  for (ii = 0; ii < (int)(sizeof(stars)/sizeof(stars[0])); ii++) {
    for (d = 0; d < 3; d++) {
      for (fl = 0; fl < 4; fl++) {
	memset(xx, 0, sizeof(xx));
	memset(serr, 0, sizeof(serr));
	strcpy(star, stars[ii]);
	retflag = swe_fixstar(star, dates[d], xflags[fl], xx, serr);
	printf("z '%s' %.17g %d -> %d", stars[ii], dates[d], (int) xflags[fl], retflag);
	for (i = 0; i < 6; i++) printf(" %.17g", xx[i]);
	printf(" '%s'", star);
	pr_serr(serr);
	printf("'\n");
      }
    }
  }
  /*************** star-based ayanamshas (S/Q kinds) ***************/
  {
    static const int32 sidmodes[] = {
      SE_SIDM_TRUE_CITRA, SE_SIDM_TRUE_REVATI, SE_SIDM_TRUE_PUSHYA,
      SE_SIDM_TRUE_SHEORAN, SE_SIDM_TRUE_MULA,
      SE_SIDM_GALCENT_0SAG, SE_SIDM_GALCENT_COCHRANE,
      SE_SIDM_GALCENT_RGILBRAND, SE_SIDM_GALCENT_MULA_WILHELM,
      SE_SIDM_GALEQU_IAU1958, SE_SIDM_GALEQU_TRUE, SE_SIDM_GALEQU_MULA,
    };
    static const double adates[] = {2451545.0, 2460000.2, 626000.2, 2000000.2};
    static const int32 aflags[] = {0, SEFLG_NONUT, SEFLG_SPEED, SEFLG_MOSEPH, SEFLG_SWIEPH};
    int m;
    for (m = 0; m < (int)(sizeof(sidmodes)/sizeof(sidmodes[0])); m++) {
      swe_set_sid_mode(sidmodes[m], 0, 0);
      printf("L %d %.17g %.17g\n", (int) sidmodes[m], 0.0, 0.0);
      for (d = 0; d < (int)(sizeof(adates)/sizeof(adates[0])); d++) {
	for (fl = 0; fl < (int)(sizeof(aflags)/sizeof(aflags[0])); fl++) {
	  memset(&mag, 0, sizeof(mag));
	  memset(serr, 0, sizeof(serr));
	  retflag = swe_get_ayanamsa_ex(adates[d], aflags[fl], &mag, serr);
	  printf("S %.17g %d -> %d %.17g", adates[d], (int) aflags[fl], retflag, mag);
	  pr_serr(serr);
	  printf("'\n");
	}
      }
    }
  }
  /* epheflag-switch exercises after star work */
  one_x(2451545.0, SE_SUN, SEFLG_MOSEPH);
  one_x(2451545.0, SE_SUN, SEFLG_JPLEPH);
  return 0;
}

static void one_x(double tjd_ut, int ipl, int32 iflag) {
  double xx[6]; char serr[AS_MAXCH]; int retflag;
  memset(xx, 0, sizeof(xx)); memset(serr, 0, sizeof(serr));
  retflag = swe_calc_ut(tjd_ut, ipl, iflag, xx, serr);
  printf("U %d %.17g %d -> %d", ipl, tjd_ut, (int) iflag, retflag);
  for (int i = 0; i < 6; i++) printf(" %.17g", xx[i]);
  pr_serr(serr);
  printf("'\n");
}
