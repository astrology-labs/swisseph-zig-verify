/* Stubs for swehouse oracle: functions referenced by swehouse.c / swephlib.c
 * but not needed for the swe_houses_armc_ex2 path we test.
 */
#include <stdio.h>
#include <string.h>
#include "swephexp.h"
#include "sweph.h"
#include "sweodef.h"

/* swed global: zero-init matches all required defaults */
TLS struct swe_data swed = {0};

FILE *swi_fopen(int ifno, char *fname, char *ephepath, char *serr) {
  (void)ifno; (void)fname; (void)ephepath; (void)serr;
  return NULL;
}

int32 swi_init_swed_if_start(void) {
  return 1;
}

int32 swi_get_denum(int32 ipli, int32 iflag) {
  (void)ipli; (void)iflag;
  return SE_DE_NUMBER;
}

int swe_calc_ut(double tjd, int32 ipl, int32 iflag, double *xp, char *serr) {
  (void)tjd; (void)ipl; (void)iflag; (void)xp; (void)serr;
  return ERR;
}

void swe_set_sid_mode(int32 sid_mode, double t0, double ayan_t0) {
  (void)sid_mode; (void)t0; (void)ayan_t0;
}

int32 swe_get_ayanamsa_ex(double tjd_et, int32 iflag, double *daya, char *serr) {
  (void)tjd_et; (void)iflag; (void)serr;
  *daya = 0.0;
  return OK;
}

void swe_revjul(double jd, int gregflag, int *jyear, int *jmon, int *jday, double *jut) {
  (void)jd; (void)gregflag;
  *jyear = 2000; *jmon = 1; *jday = 1; *jut = 0.0;
}
