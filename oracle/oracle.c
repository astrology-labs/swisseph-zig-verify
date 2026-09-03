/* Differential-testing oracle for swedate functions.
 * Prints results of swe_julday / swe_revjul / swe_date_conversion /
 * swe_utc_time_zone for a deterministic corpus of inputs, one CSV-ish
 * line per case, so the Zig port can be compared bit-for-bit.
 * Build: cc -g -O0 zig/oracle.c swedate.o zig/oracle_stubs.c -lm -o zig/oracle
 */
#include <stdio.h>
#include "swephexp.h"

double swe_deltat_ex(double tjd, int32 ifl, char *serr) {
  (void)tjd; (void)ifl; (void)serr;
  return 0.0;
}

/* stubs: init_leapsec() references the global context; our tested
 * functions never reach it for the corpus used here. */
struct swe_data;
static char swed_storage[4096];
char *swed = swed_storage;

FILE *swi_fopen(int ifno, char *fname, char *mode, int32 *fsize) {
  (void)ifno; (void)fname; (void)mode; (void)fsize;
  return NULL;
}

int main(void) {
  int year, month, day, greg;
  double hour, frac;
  for (year = -4712; year <= 3000; year += 7) {
    for (month = 1; month <= 12; month++) {
      for (day = 1; day <= 28; day += 9) {
        for (hour = 0.0, frac = 0.0; hour < 24.0; hour += 3.75) {
          frac += 0.0;
          for (greg = 0; greg <= 1; greg++) {
            double jd = swe_julday(year, month, day, hour, greg);
            int ry, rm, rd; double rut;
            double tjd = 0;
            int rc;
            swe_revjul(jd, greg, &ry, &rm, &rd, &rut);
            rc = swe_date_conversion(year, month, day, hour,
                                     greg ? 'g' : 'j', &tjd);
            printf("J %d %d %d %.17g %d -> %.17g\n", year, month, day, hour, greg, jd);
            printf("R %.17g %d -> %d %d %d %.17g\n", jd, greg, ry, rm, rd, rut);
            printf("C %d %d %d %.17g %c -> %d %.17g\n", year, month, day, hour,
                   greg ? 'g' : 'j', rc, tjd);
          }
        }
      }
    }
  }
  /* timezone conversion round cases */
  {
    int y, mo, d, h, mi, out_y, out_mo, out_d, out_h, out_mi;
    double s, tz, out_s;
    for (y = 1950; y <= 2050; y += 17) {
      for (mo = 1; mo <= 12; mo += 5) {
        for (d = 1; d <= 28; d += 13) {
          for (h = 0; h <= 23; h += 11) {
            for (mi = 0; mi <= 45; mi += 45) {
              for (s = 0.0; s < 60.0; s += 23.75) {
                for (tz = -13.0; tz <= 13.0; tz += 6.5) {
                  swe_utc_time_zone(y, mo, d, h, mi, s, tz,
                                    &out_y, &out_mo, &out_d, &out_h, &out_mi, &out_s);
                  printf("T %d %d %d %d %d %.17g %.17g -> %d %d %d %d %d %.17g\n",
                         y, mo, d, h, mi, s, tz,
                         out_y, out_mo, out_d, out_h, out_mi, out_s);
                }
              }
            }
          }
        }
      }
    }
  }
  return 0;
}
