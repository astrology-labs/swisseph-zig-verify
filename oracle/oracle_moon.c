/* C oracle for swemmoon differential testing.
 * Runs the ORIGINAL C code (swemmoon.c + the swephlib.c helpers it calls:
 * swi_epsiln + Vondrak obliquity, swi_precess family, swi_coortrf2/polcart/
 * cartpol/mod2PI, swe_degnorm) over a deterministic corpus.
 * One line per case, doubles as %.17g (exact round-trip).
 *
 * swed.oec is filled exactly like sweph.c's calc_epsilon():
 *   e->eps = swi_epsiln(tjd, iflag); e->seps = sin(e->eps); e->ceps = cos(e->eps);
 * astro_models are explicit corpus inputs (3 ints) so every precession/
 * obliquity model branch is gated.
 *
 * Stub functions satisfy linker refs from untested swephlib.c code paths only;
 * swe_revjul comes from the real swedate.c.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "swephexp.h"
#include "sweph.h"
#include "swephlib.h"

struct swe_data swed;

/* stubs for linker refs pulled in by swephlib.c code paths the corpus
 * never calls (file I/O / ephemeris bookkeeping) */
int32 swi_get_denum(int32 ipli, int32 iflag) { (void)ipli; (void)iflag; return 0; }
int32 swi_init_swed_if_start(void) { return 1; }
FILE *swi_fopen(int ifno, char *fname, char *ephepath, char *serr) { (void)ifno; (void)fname; (void)ephepath; (void)serr; return NULL; }

/* serr messages can contain '\n'; escape it so each case stays on one
 * physical line (parse(format(x)) == x). */
static void pr_serr(const char *serr) {
  const char *p;
  printf(" serr='");
  for (p = serr; *p; p++) {
    if (*p == '\n') printf("\\n");
    else putchar(*p);
  }
}

static void set_models(int pm, int pms, int jh) {
  memset(swed.astro_models, 0, sizeof(swed.astro_models));
  if (pm)  swed.astro_models[SE_MODEL_PREC_LONGTERM] = pm;
  if (pms) swed.astro_models[SE_MODEL_PREC_SHORTTERM] = pms;
  if (jh)  swed.astro_models[SE_MODEL_JPLHORA_MODE] = jh;
}

/* fill swed.oec exactly like sweph.c calc_epsilon() */
static void calc_epsilon(double tjd, int32 iflag, struct epsilon *e)
{
  e->teps = tjd;
  e->eps = swi_epsiln(tjd, iflag);
  e->seps = sin(e->eps);
  e->ceps = cos(e->eps);
}

int main(void) {
  int i, retc;
  double tjd, xx[6], eps;
  char serr[AS_MAXCH];
  static const int pms_all[] = {0,
    SEMOD_PREC_IAU_1976, SEMOD_PREC_LASKAR_1986, SEMOD_PREC_WILL_EPS_LASK,
    SEMOD_PREC_WILLIAMS_1994, SEMOD_PREC_SIMON_1994, SEMOD_PREC_IAU_2000,
    SEMOD_PREC_BRETAGNON_2003, SEMOD_PREC_IAU_2006, SEMOD_PREC_VONDRAK_2011,
    SEMOD_PREC_OWEN_1990, SEMOD_PREC_NEWCOMB};
  static const int jhs[] = {0, SEMOD_JPLHORA_1, SEMOD_JPLHORA_2, SEMOD_JPLHORA_3};
  static const int32 iflags[] = {0, SEFLG_JPLHOR, SEFLG_JPLHOR_APPROX};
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

  /* --- kind E: swi_epsiln over model/J/iflag matrix --- */
  for (i = 0; i < (int)(sizeof(Js)/sizeof(Js[0])); i++) {
    int ipm, ipms, ijh, ifl;
    for (ipm = 0; ipm < (int)(sizeof(pms_all)/sizeof(pms_all[0])); ipm++) {
      for (ipms = 0; ipms < 4; ipms++) {
	for (ijh = 0; ijh < 4; ijh++) {
	  int fl;
	  for (fl = 0; fl < 3; fl++) {
	    set_models(pms_all[ipm], pms_all[ipms], jhs[ijh]);
	    printf("E %.17g %d %d %d %d -> %.17g\n", Js[i], iflags[fl],
		pms_all[ipm], pms_all[ipms], jhs[ijh],
		swi_epsiln(Js[i], iflags[fl]));
	  }
	}
      }
    }
  }

  /* --- kind V: swi_precess over vectors/dates/directions/models --- */
  {
    static const double vecs[][3] = {
      {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.3, -0.5, 0.8}, {0.52, 0.61, 0.6},
    };
    int iv, idir;
    for (i = 0; i < (int)(sizeof(Js)/sizeof(Js[0])); i++) {
      for (iv = 0; iv < 5; iv++) {
	for (idir = 1; idir >= -1; idir -= 2) {
	  int ipm, ipms, ijh, fl;
	  for (ipm = 0; ipm < (int)(sizeof(pms_all)/sizeof(pms_all[0])); ipm++) {
	    for (ipms = 0; ipms < 4; ipms++) {
	      for (ijh = 0; ijh < 4; ijh++) {
		for (fl = 0; fl < 3; fl++) {
		  double v[3];
		  v[0] = vecs[iv][0]; v[1] = vecs[iv][1]; v[2] = vecs[iv][2];
		  set_models(pms_all[ipm], pms_all[ipms], jhs[ijh]);
		  swi_precess(v, Js[i], iflags[fl], idir);
		  printf("V %.17g %.17g %.17g %.17g %d %d %d %d %d -> %.17g %.17g %.17g\n",
		      vecs[iv][0], vecs[iv][1], vecs[iv][2], Js[i],
		      (int) iflags[fl], idir,
		      pms_all[ipm], pms_all[ipms], jhs[ijh],
		      v[0], v[1], v[2]);
		}
	      }
	    }
	  }
	}
      }
    }
  }

  /* --- kind M: swi_moshmoon over the full valid range, default models --- */
  {
    const double start = MOSHLUEPH_START - 0.2;  /* 625000.3 */
    const double end   = MOSHLUEPH_END + 0.2;    /* 2818000.7 */
    const double step = 11.0;
    long n = (long) ((end - start) / step);
    long k;
    set_models(0, 0, 0);
    for (k = 0; k <= n; k++) {
      tjd = start + k * step;
      memset(xx, 0, sizeof(xx));
      memset(serr, 0, sizeof(serr));
      calc_epsilon(tjd, 0, &swed.oec);
      retc = swi_moshmoon(tjd, FALSE, xx, serr);
      printf("M %.17g -> %d %.17g %.17g %.17g %.17g %.17g %.17g",
	  tjd, retc, xx[0], xx[1], xx[2], xx[3], xx[4], xx[5]);
      pr_serr(serr);
      printf("'\n");
    }
    /* boundary / error cases: range is [START-0.2, END+0.2] inclusive */
    {
      static const double edges[] = {
	MOSHLUEPH_START - 0.2,             /* first valid */
	MOSHLUEPH_START - 0.2 + 1e-9,      /* just inside */
	MOSHLUEPH_START - 0.2 - 1e-9,      /* just outside -> ERR */
	MOSHLUEPH_START - 0.7,             /* outside -> ERR */
	MOSHLUEPH_END + 0.2,               /* last valid */
	MOSHLUEPH_END + 0.2 - 1e-9,        /* just inside */
	MOSHLUEPH_END + 0.2 + 1e-9,        /* just outside -> ERR */
	2451545.0,                          /* J2000 */
	2437684.5,                          /* HORIZONS_TJD0 */
      };
      int e;
      for (e = 0; e < (int)(sizeof(edges)/sizeof(edges[0])); e++) {
	tjd = edges[e];
	memset(xx, 0, sizeof(xx));
	memset(serr, 0, sizeof(serr));
	calc_epsilon(tjd, 0, &swed.oec);
	retc = swi_moshmoon(tjd, FALSE, xx, serr);
	printf("M %.17g -> %d %.17g %.17g %.17g %.17g %.17g %.17g",
	    tjd, retc, xx[0], xx[1], xx[2], xx[3], xx[4], xx[5]);
	pr_serr(serr);
	printf("'\n");
      }
    }
  }
  /* --- kinds F/I/G/K/W: mean node, mean apogee, intp apsides, lunar elements --- */
  set_models(0, 0, 0);
  {
    static const double wstep = 11111.1;
    double J;
    for (J = JPL_DE431_START; J <= JPL_DE431_END; J += wstep) {
      double pol[3], node, dnode, peri, dperi;
      memset(serr, 0, sizeof(serr));
      retc = swi_mean_node(J, pol, serr);
      printf("F %.17g -> %d %.17g %.17g %.17g", J, retc, pol[0], pol[1], pol[2]);
      pr_serr(serr); printf("'\n");
      memset(serr, 0, sizeof(serr));
      retc = swi_mean_apog(J, pol, serr);
      printf("I %.17g -> %d %.17g %.17g %.17g", J, retc, pol[0], pol[1], pol[2]);
      pr_serr(serr); printf("'\n");
      memset(pol, 0, sizeof(pol));
      swi_mean_lunar_elements(J, &node, &dnode, &peri, &dperi);
      printf("W %.17g -> %.17g %.17g %.17g %.17g\n", J, node, dnode, peri, dperi);
    }
    /* boundary / out-of-range cases (range is [MOSHNDEPH_START, MOSHNDEPH_END]) */
    {
      static const double edges[] = {
        MOSHNDEPH_START, MOSHNDEPH_START - 1e-6, MOSHNDEPH_START + 1e-6,
        MOSHNDEPH_END, MOSHNDEPH_END - 1e-6, MOSHNDEPH_END + 1e-6,
        JPL_DE431_START - 1, JPL_DE431_END + 1,
      };
      int e;
      double pol[3], node, dnode, peri, dperi;
      for (e = 0; e < (int)(sizeof(edges)/sizeof(edges[0])); e++) {
        double J = edges[e];
        memset(pol, 0, sizeof(pol));
        memset(serr, 0, sizeof(serr));
        retc = swi_mean_node(J, pol, serr);
        printf("F %.17g -> %d %.17g %.17g %.17g", J, retc, pol[0], pol[1], pol[2]);
        pr_serr(serr); printf("'\n");
        memset(pol, 0, sizeof(pol));
        memset(serr, 0, sizeof(serr));
        retc = swi_mean_apog(J, pol, serr);
        printf("I %.17g -> %d %.17g %.17g %.17g", J, retc, pol[0], pol[1], pol[2]);
        pr_serr(serr); printf("'\n");
      }
    }
    /* interpolated apsides: perigee (G) and apogee (K) */
    {
      const double start = MOSHLUEPH_START - 0.2;
      const double end = MOSHLUEPH_END + 0.2;
      const double step = 14590.0;
      long n = (long) ((end - start) / step);
      long k;
      for (k = 0; k <= n; k++) {
        double J = start + k * step;
        double pol[3];
        memset(pol, 0, sizeof(pol));
        memset(serr, 0, sizeof(serr));
        retc = swi_intp_apsides(J, pol, SEI_INTP_PERG);
        printf("G %.17g -> %d %.17g %.17g %.17g", J, retc, pol[0], pol[1], pol[2]);
        pr_serr(serr); printf("'\n");
        memset(pol, 0, sizeof(pol));
        memset(serr, 0, sizeof(serr));
        retc = swi_intp_apsides(J, pol, SEI_INTP_APOG);
        printf("K %.17g -> %d %.17g %.17g %.17g", J, retc, pol[0], pol[1], pol[2]);
        pr_serr(serr); printf("'\n");
      }
    }
  }
  return 0;
}
