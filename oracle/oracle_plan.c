/* C oracle for swemplan differential testing.
 * Runs the ORIGINAL C code (swemplan.c + swephlib.c helpers) over a
 * deterministic corpus. One line per case, doubles as %.17g.
 *
 * swed.oec2000 is filled once (calc_epsilon(J2000, 0) pattern);
 * swed.oec per case (calc_epsilon(tjd, 0)).
 * Calls use do_save=FALSE, so the plan_data caches are never written
 * and there is no call-order dependence.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "swephexp.h"
#include "sweph.h"
#include "swephlib.h"

struct swe_data swed;

/* stubs for linker refs from untested swephlib.c code paths */
int32 swi_get_denum(int32 ipli, int32 iflag) { (void)ipli; (void)iflag; return 0; }
int32 swi_init_swed_if_start(void) { return 1; }
FILE *swi_fopen(int ifno, char *fname, char *ephepath, char *serr) { (void)ifno; (void)fname; (void)ephepath; (void)serr; return NULL; }

static void pr_serr(const char *serr) {
  const char *p;
  printf(" serr='");
  for (p = serr; *p; p++) {
    if (*p == '\n') printf("\\n");
    else putchar(*p);
  }
}

/* sweph.c calc_epsilon pattern */
static void calc_epsilon(double tjd, int32 iflag, struct epsilon *e)
{
  e->teps = tjd;
  e->eps = swi_epsiln(tjd, iflag);
  e->seps = sin(e->eps);
  e->ceps = cos(e->eps);
}

int main(void) {
  int i, retc;
  double tjd, xp[6], xe[6];
  char serr[AS_MAXCH];
  /* internal planet numbers exercised by swi_moshplan */
  static const int ipnis[] = {SEI_EMB, SEI_MERCURY, SEI_VENUS, SEI_MARS,
    SEI_JUPITER, SEI_SATURN, SEI_URANUS, SEI_NEPTUNE, SEI_PLUTO};
  const double start = MOSHPLEPH_START - 0.3;  /* 625000.2 */
  const double end   = MOSHPLEPH_END + 0.3;    /* 2818000.8 */

  calc_epsilon(J2000, 0, &swed.oec2000);
  memset(swed.astro_models, 0, sizeof(swed.astro_models));

  /* kind A: swi_moshplan over the full valid range for all bodies */
  {
    const double step = 101.3;
    long n = (long) ((end - start) / step);
    long k;
    int ii;
    for (k = 0; k <= n; k++) {
      tjd = start + k * step;
      calc_epsilon(tjd, 0, &swed.oec);
      for (ii = 0; ii < (int)(sizeof(ipnis)/sizeof(ipnis[0])); ii++) {
	int ipli = ipnis[ii];
	memset(xp, 0, sizeof(xp));
	memset(xe, 0, sizeof(xe));
	memset(serr, 0, sizeof(serr));
	retc = swi_moshplan(tjd, ipli, FALSE, xp, xe, serr);
	printf("A %d %.17g -> %d", ipli, tjd, retc);
	for (i = 0; i < 6; i++) printf(" %.17g", xp[i]);
	for (i = 0; i < 6; i++) printf(" %.17g", xe[i]);
	pr_serr(serr);
	printf("'\n");
      }
    }
    /* boundary / error cases: range is [START-0.3, END+0.3] inclusive */
    {
      static const double edges[] = {
	MOSHPLEPH_START - 0.3,
	MOSHPLEPH_START - 0.3 + 1e-9,
	MOSHPLEPH_START - 0.3 - 1e-9,
	MOSHPLEPH_START - 0.8,
	MOSHPLEPH_END + 0.3,
	MOSHPLEPH_END + 0.3 - 1e-9,
	MOSHPLEPH_END + 0.3 + 1e-9,
	J2000,
      };
      int e;
      for (e = 0; e < (int)(sizeof(edges)/sizeof(edges[0])); e++) {
	tjd = edges[e];
	calc_epsilon(tjd, 0, &swed.oec);
	for (ii = 0; ii < (int)(sizeof(ipnis)/sizeof(ipnis[0])); ii++) {
	  int ipli = ipnis[ii];
	  memset(xp, 0, sizeof(xp));
	  memset(xe, 0, sizeof(xe));
	  memset(serr, 0, sizeof(serr));
	  retc = swi_moshplan(tjd, ipli, FALSE, xp, xe, serr);
	  printf("A %d %.17g -> %d", ipli, tjd, retc);
	  for (i = 0; i < 6; i++) printf(" %.17g", xp[i]);
	  for (i = 0; i < 6; i++) printf(" %.17g", xe[i]);
	  pr_serr(serr);
	  printf("'\n");
	}
      }
    }
  }
  return 0;
}
