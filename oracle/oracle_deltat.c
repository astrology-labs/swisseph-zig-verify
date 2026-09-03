/* Delta-T oracle: links the ORIGINAL swephlib.c and computes
 * swe_deltat_ex(tjd, -1, NULL) for every delta-T model over a sweep of
 * Julian dates. Uses default swed state (no ephemeris files), so the
 * result is fully deterministic.
 * Build:
 *   cc -g -O0 -I.. -c ../swephlib.c -o swephlib.o
 *   cc -g -O0 -I.. oracle_deltat.c swephlib.o -o oracle_deltat
 */
#include <stdio.h>
#include <math.h>
#include "swephexp.h"
#include "sweodef.h"
#include "sweph.h"
#include "swephlib.h"

/* Provide the global swed (normally defined in sweph.c). Zero-init matches
 * all required defaults (bools=FALSE, astro_models=0 -> default models). */
TLS struct swe_data swed = {0};

/* stub: never open ephemeris/deltat files in the oracle */
FILE *swi_fopen(int ifno, char *fname, char *ephepath, char *serr) {
  (void)ifno; (void)fname; (void)ephepath; (void)serr;
  return NULL;
}
/* stub: we only test the default (iflag==-1) path, which never calls this */
int32 swi_init_swed_if_start(void) {
  return 1;
}
/* stub: only used by model-string parsing, not the default path */
int32 swi_get_denum(int32 ipli, int32 iflag) {
  (void)ipli; (void)iflag;
  return SE_DE_NUMBER;
}

int main(void) {
  int model, i;
  double jd, jd_base;
  int models[7] = {0, 1, 2, 3, 4, 5, -1}; /* -1 = unset (also default) */
  /* SWE: reset model to unset (0) and sweep */
  for (model = 0; model < 7; model++) {
    swed.astro_models[SE_MODEL_DELTAT] = (model == 6) ? 0 : models[model];
    for (i = 0; i < 4000; i++) {
      /* Y (calendar year) from -3200 to +2600, ~1.45 y steps -> covers
       * deep past, -720 boundary, 1600/1620/1955/2028 region, and future. */
      double Y = -3200.0 + i * 1.4508;
      jd = 2451545.0 + (Y - 2000.0) * 365.25;
      printf("D %d %.17g -> %.17g\n", swed.astro_models[SE_MODEL_DELTAT], jd,
             swe_deltat_ex(jd, -1, NULL));
    }
    /* boundary dates of interest */
    double tjd_bounds[12] = {
      1458085.5,   /* y=-720 start */
      2317746.130902778,  /* espenak/meeus boundary */
      2420026.5,   /* 1600 */
      2435108.5,   /* 1955 AA boundary */
      2441317.5,   /* 1972 */
      2469807.5,   /* 2050 */
      2500000.5,
      2305447.5,   /* 1600 dtcf16 boundary */
      2385800.5,   /* 1820 */
      2451910.5,   /* 2001 */
    };
    (void)jd_base;
    for (i = 0; i < 11; i++) {
      printf("D %d %.17g -> %.17g\n", swed.astro_models[SE_MODEL_DELTAT],
             tjd_bounds[i], swe_deltat_ex(tjd_bounds[i], -1, NULL));
    }
  }
  return 0;
}
