/* C oracle for swehouse differential testing.
 * Runs the ORIGINAL C house code over a deterministic corpus and prints
 * one line per case: doubles as %.17g (exact round-trip).
 * Stub functions satisfy linker refs from untested higher-layer code only;
 * the tested paths (swe_houses_armc_ex2, swe_house_pos, swe_cotrans,
 * swe_house_name) use only real code from swehouse.c + swephlib.c.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "swephexp.h"
#include "sweph.h"

/* swephlib.c provides: swe_degnorm, swe_radnorm, swe_difdeg2n, swe_cotrans
 * swehouse.c provides: swe_houses_armc_ex2, swe_houses_armc, swe_house_pos,
 *                      swe_house_name
 * Remaining external refs of swehouse.c (only referenced by sidereal /
 * swe_houses_ex2 code paths, which the corpus never calls) are stubbed: */
struct swe_data swed;

int32 swe_get_ayanamsa_ex(double tjd, int32 iflag, double *daya, char *serr) { (void)tjd; (void)iflag; (void)daya; (void)serr; return 0; }
int swe_calc_ut(double tjd, int ipl, int32 iflag, double *xx, char *serr) { (void)tjd; (void)ipl; (void)iflag; (void)xx; (void)serr; return 0; }
void swe_set_sid_mode(int32 sid_mode, double t0, double ayan_t0) { (void)sid_mode; (void)t0; (void)ayan_t0; }
/* stubs for linker refs pulled in by swephlib.c code paths the corpus
 * never calls (file I/O / ephemeris bookkeeping) */
void swe_revjul(double jd, int gregflag, int *y, int *m, int *d, double *ut) { (void)jd; (void)gregflag; (void)y; (void)m; (void)d; (void)ut; }
FILE *swi_fopen(int ifno, char *fname, char *ephepath, char *serr) { (void)ifno; (void)fname; (void)ephepath; (void)serr; return NULL; }
int32 swi_get_denum(int32 ipli, int32 iflag) { (void)ipli; (void)iflag; return 0; }
int32 swi_init_swed_if_start(void) { return 0; }


static void pr_d(const char *name, const double *a, int n) {
  int i;
  for (i = 0; i < n; i++) printf(" %s%d=%.17g", name, i, a[i]);
}

/* serr messages can contain '\n' (simplified-algorithm note); escape it so
 * each case stays on one physical line (parse(format(x)) == x). */
static void pr_serr(const char *serr) {
  const char *p;
  printf(" serr='");
  for (p = serr; *p; p++) {
    if (*p == '\n') printf("\\n");
    else putchar(*p);
  }
}

int main(void) {
  double armc, geolat, eps;
  int ihs, iflag, ieps;
  double cusp[37], cusp_speed[37], ascmc[10], ascmc_speed[10];
  double xpin[6];
  char serr[256];
  int ih, retc;
  static const char hs[] = "ABCDEFGHIJKLMNOPQRSTUVWXY";
  static const double eps_vals[] = {23.43673046, 0.0, 23.8, 24.0, 10.0};

  /* corpus: armc x geolat x eps x hsys x speed-flags */
  for (ihs = 0; ihs < 25; ihs++) {
    for (iflag = 0; iflag < 4; iflag++) {
      for (armc = 0.0; armc < 360.0; armc += 7.317) {
	for (geolat = -89.5; geolat <= 89.5; geolat += 17.9) {
	  for (ieps = 0; ieps < 5; ieps++) {
	    memset(cusp, 0, sizeof(cusp));
	    memset(cusp_speed, 0, sizeof(cusp_speed));
	    memset(ascmc, 0, sizeof(ascmc));
	    memset(ascmc_speed, 0, sizeof(ascmc_speed));
	    memset(serr, 0, sizeof(serr));
	    ascmc[9] = 12.3;	/* sunshine sun declination input */
	    retc = swe_houses_armc_ex2(armc, geolat, eps_vals[ieps], hs[ihs],
		cusp, ascmc,
		(iflag & 1) ? cusp_speed : NULL,
		(iflag & 2) ? ascmc_speed : NULL,
		serr);
	    printf("H %c %.17g %.17g %.17g %d -> %d", hs[ihs], armc, geolat,
		eps_vals[ieps], iflag, retc);
	    { int ito = (toupper(hs[ihs]) == 'G') ? 36 : 12;
	      pr_d("c", cusp, ito + 1);
	      pr_d("a", ascmc, 10);
	      if (iflag & 1) pr_d("s", cusp_speed, ito + 1);
	      if (iflag & 2) pr_d("b", ascmc_speed, 10);
	    }
	    pr_serr(serr); printf("'\n");
	  }
	}
      }
    }
  }
  /* swe_house_pos corpus: planet positions incl. near-cusp cases */
  {
    double la, lo;
    int hs2, k;
    for (hs2 = 0; hs2 < 25; hs2++) {
      for (armc = 0.0; armc < 360.0; armc += 53.7) {
	for (la = -66.0; la <= 66.0; la += 22.0) {
	  for (lo = 0.0; lo < 360.0; lo += 37.1) {
	    for (k = 0; k < 5; k++) {
	      xpin[0] = swe_degnorm(lo + k * 0.0001);
	      xpin[1] = (k == 4) ? 5.0 : 0.0;
	      xpin[2] = 1;
	      memset(serr, 0, sizeof(serr));
	      { double hp = swe_house_pos(armc, la, eps_vals[0], hs[hs2], xpin, serr);
		printf("P %c %.17g %.17g %.17g %.17g %.17g -> %.17g",
		    hs[hs2], armc, la, eps_vals[0], xpin[0], xpin[1], hp);
		pr_serr(serr); printf("'\n");
	      }
	    }
	  }
	}
      }
    }
  }
  /* swe_cotrans corpus */
  {
    double x[3], y[3];
    double lo2, la2;
    int e;
    for (e = 0; e < 5; e++) {
      for (lo2 = 0.0; lo2 < 360.0; lo2 += 11.3) {
	for (la2 = -85.0; la2 <= 85.0; la2 += 17.0) {
	  x[0] = lo2; x[1] = la2; x[2] = 1.0;
	  swe_cotrans(x, y, eps_vals[e]);
	  printf("T %.17g %.17g %.17g %.17g -> %.17g %.17g %.17g\n",
	      x[0], x[1], x[2], eps_vals[e], y[0], y[1], y[2]);
	}
      }
    }
  }
  /* swe_house_name: all 256 char codes */
  for (ih = 0; ih < 256; ih++)
    printf("N %d -> '%s'\n", ih, swe_house_name(ih));
  return 0;
}

