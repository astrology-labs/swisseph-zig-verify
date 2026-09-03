/* C oracle for nutation + sidereal time differential testing.
 * Runs the ORIGINAL C code (swephlib.c nutation/sidtime families) over a
 * deterministic corpus. One line per case, doubles as %.17g.
 *
 * astro_models are explicit corpus inputs (nut / jplhora / bias / sidt)
 * so every model branch is gated. EOP tables are empty (no eop.txt loaded),
 * which makes the SEFLG_JPLHOR dpsi/deps path degenerate deterministically
 * to zero corrections; swe_set_interpolate_nut is never enabled.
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
  printf("'");
}

static void set_models(int nut, int jplhora, int bias, int sidt) {
  memset(swed.astro_models, 0, sizeof(swed.astro_models));
  if (nut)     swed.astro_models[SE_MODEL_NUT] = nut;
  if (jplhora) swed.astro_models[SE_MODEL_JPLHORA_MODE] = jplhora;
  if (bias)    swed.astro_models[SE_MODEL_BIAS] = bias;
  if (sidt)    swed.astro_models[SE_MODEL_SIDT] = sidt;
}

int main(void) {
  int i, k;
  double tjd, nutlo[2], x[6], st;
  static const int nuts[] = {0,
    SEMOD_NUT_IAU_1980, SEMOD_NUT_IAU_CORR_1987, SEMOD_NUT_IAU_2000A,
    SEMOD_NUT_IAU_2000B, SEMOD_NUT_WOOLARD};
  static const int jhs[] = {0, SEMOD_JPLHORA_1, SEMOD_JPLHORA_2, SEMOD_JPLHORA_3};
  static const int biass[] = {0, SEMOD_BIAS_NONE, SEMOD_BIAS_IAU2000, SEMOD_BIAS_IAU2006};
  static const int sidts[] = {0,
    SEMOD_SIDT_IAU_1976, SEMOD_SIDT_IAU_2006, SEMOD_SIDT_IERS_CONV_2010,
    SEMOD_SIDT_LONGTERM};
  /* SEFLG_JPLHOR without loaded EOP tables is an unreachable real-library
   * path (load_dpsi_deps runs only from swe_set_jpl_file); excluded here. */
  static const int32 iflags[] = {0, SEFLG_JPLHOR_APPROX, SEFLG_SPEED,
    SEFLG_JPLHOR_APPROX | SEFLG_SPEED};
  static const double Js[] = {
    2451545.0,
    2451545.0 + 36525.0 * -300, 2451545.0 + 36525.0 * -100,
    2451545.0 + 36525.0 * -76,  2451545.0 + 36525.0 * -30,
    2451545.0 + 36525.0 * -2,   2451545.0 + 36525.0 * -1,
    2451545.0 + 36525.0 * 1,    2451545.0 + 36525.0 * 2,
    2451545.0 + 36525.0 * 30,   2451545.0 + 36525.0 * 74,
    2451545.0 + 36525.0 * 76,   2451545.0 + 36525.0 * 100,
    2451545.0 + 36525.0 * 200,  2451545.0 + 36525.0 * 240,
    2451545.0 + 36525.0 * 260,  2451545.0 + 36525.0 * 343,
    2451545.0 + 36525.0 * 500,
    2378131.5, 2378131.6, 2525323.4, 2525323.5,
    HORIZONS_TJD0_DPSI_DEPS_IAU1980,
  };
  static const double vecs[][3] = {
    {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.3, -0.5, 0.8}, {0.52, 0.61, 0.6},
  };

  /* kind B: swi_nutation(J, iflag) with nut/jplhora model matrix */
  fprintf(stderr, "MARK B\n");
  for (i = 0; i < (int)(sizeof(Js)/sizeof(Js[0])); i++) {
    int inut, ijh, fl;
    for (inut = 0; inut < (int)(sizeof(nuts)/sizeof(nuts[0])); inut++) {
      for (ijh = 0; ijh < 4; ijh++) {
	for (fl = 0; fl < 3; fl++) {
	  set_models(nuts[inut], jhs[ijh], 0, 0);
	  swi_nutation(Js[i], iflags[fl], nutlo);
	  printf("B %.17g %d %d %d -> %.17g %.17g\n", Js[i], (int) iflags[fl],
	      nuts[inut], jhs[ijh], nutlo[0], nutlo[1]);
	}
      }
    }
  }

  fprintf(stderr, "MARK O\n");
  /* kind O: swi_bias(x, tjd, iflag) with bias/jplhora model matrix */
  for (i = 0; i < (int)(sizeof(Js)/sizeof(Js[0])); i++) {
    int ib, ijh, fl, iv, idir;
    for (iv = 0; iv < 5; iv++) {
      for (idir = 1; idir >= 0; idir--) {
	for (ib = 0; ib < (int)(sizeof(biass)/sizeof(biass[0])); ib++) {
	  for (ijh = 0; ijh < 4; ijh++) {
	    for (fl = 0; fl < (int)(sizeof(iflags)/sizeof(iflags[0])); fl++) {
	      set_models(0, jhs[ijh], biass[ib], 0);
	      x[0] = vecs[iv][0]; x[1] = vecs[iv][1]; x[2] = vecs[iv][2];
	      x[3] = 0.01; x[4] = -0.02; x[5] = 0.003;
	      swi_bias(x, Js[i], iflags[fl], idir);
	      printf("O %.17g %.17g %.17g %.17g %d %d %d %d -> %.17g %.17g %.17g %.17g %.17g %.17g\n",
		  vecs[iv][0], vecs[iv][1], vecs[iv][2], Js[i],
		  (int) iflags[fl], idir, biass[ib], jhs[ijh],
		  x[0], x[1], x[2], x[3], x[4], x[5]);
	    }
	  }
	}
      }
    }
  }

  fprintf(stderr, "MARK X\n");
  /* kind X: swi_icrs2fk5(x, iflag) */
  for (i = 0; i < (int)(sizeof(Js)/sizeof(Js[0])); i += 4) {
    int iv, fl, idir;
    (void) i;
    for (iv = 0; iv < 5; iv++) {
      for (fl = 0; fl < (int)(sizeof(iflags)/sizeof(iflags[0])); fl++) {
	for (idir = 1; idir >= 0; idir--) {
	  set_models(0, 0, 0, 0);
	  x[0] = vecs[iv][0]; x[1] = vecs[iv][1]; x[2] = vecs[iv][2];
	  x[3] = 0.01; x[4] = -0.02; x[5] = 0.003;
	  swi_icrs2fk5(x, iflags[fl], idir);
	  printf("X %.17g %.17g %.17g %d %d -> %.17g %.17g %.17g %.17g %.17g %.17g\n",
	      vecs[iv][0], vecs[iv][1], vecs[iv][2], (int) iflags[fl], idir,
	      x[0], x[1], x[2], x[3], x[4], x[5]);
	}
      }
    }
  }

  fprintf(stderr, "MARK Y\n");
  /* kind Y: swe_sidtime0(tjd, eps, nut) with sidt model matrix;
   * eps/nut are explicit inputs */
  for (i = 0; i < (int)(sizeof(Js)/sizeof(Js[0])); i++) {
    int isid;
    double epsin, nutin;
    for (isid = 0; isid < (int)(sizeof(sidts)/sizeof(sidts[0])); isid++) {
      for (k = 0; k < 3; k++) {
	if (k == 0) { epsin = 23.4392911; nutin = -0.00385; }
	else if (k == 1) { epsin = 0; nutin = -0.00385; }
	else { epsin = 23.4360755; nutin = 0.0; }
	set_models(0, 0, 0, sidts[isid]);
	st = swe_sidtime0(Js[i], epsin, nutin);
	printf("Y %.17g %.17g %.17g %d -> %.17g\n", Js[i], epsin, nutin,
	    sidts[isid], st);
      }
    }
  }

  fprintf(stderr, "MARK Z\n");
  /* kind Z: swe_sidtime(tjd_ut) — full integration
   * (deltat + epsiln + nutation + sidtime0), sidt model matrix */
  {
    const double start = 625000.2;
    const double end = 2818000.8;
    const double step = 50003.0;
    long n = (long) ((end - start) / step);
    long kk;
    int isid;
    for (kk = 0; kk <= n; kk++) {
      tjd = start + kk * step;
      for (isid = 0; isid < (int)(sizeof(sidts)/sizeof(sidts[0])); isid++) {
	set_models(0, 0, 0, sidts[isid]);
	st = swe_sidtime(tjd);
	printf("Z %.17g %d -> %.17g\n", tjd, sidts[isid], st);
      }
    }
    tjd = J2000;
    for (isid = 0; isid < (int)(sizeof(sidts)/sizeof(sidts[0])); isid++) {
      set_models(0, 0, 0, sidts[isid]);
      st = swe_sidtime(tjd);
      printf("Z %.17g %d -> %.17g\n", tjd, sidts[isid], st);
    }
  }
  return 0;
}
