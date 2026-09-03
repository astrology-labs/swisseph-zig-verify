/* Differential-testing oracle for swehouse functions.
 * Calls swe_houses_armc_ex2() over a deterministic corpus and prints
 * results so the Zig port can be compared bit-for-bit.
 *
 * Build:
 *   cc -g -O0 -ffp-contract=off -I.. -c ../swehouse.c -o swehouse.o
 *   cc -g -O0 -ffp-contract=off -I.. -c ../swephlib.c -o swephlib.o
 *   cc -g -O0 -ffp-contract=off -I.. oracle_swehouse.c swehouse.o swephlib.o -lm -o oracle_swehouse
 */
#include <stdio.h>
#include <math.h>
#include "swephexp.h"
#include "swehouse.h"

int main(void) {
  double armc, geolat, eps;
  int hsys;
  int ito;
  int retc;
  double cusp[37];
  double ascmc[10];
  int i, j;
  char hsys_list[] = {
    'A', 'B', 'C', 'D', 'E', 'G', 'H', 'I',
    'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R',
    'S', 'T', 'U', 'V', 'W', 'X', 'Y', '\0'
  };
  for (armc = 0.0; armc < 360.0; armc += 30.0) {
    for (geolat = -60.0; geolat <= 60.0; geolat += 30.0) {
      for (eps = 23.0; eps <= 24.0; eps += 0.5) {
        for (j = 0; hsys_list[j] != '\0'; j++) {
          hsys = hsys_list[j];
          if (hsys == 'G')
            ito = 36;
          else
            ito = 12;
          for (i = 0; i <= ito; i++)
            cusp[i] = 0.0;
          for (i = 0; i < 10; i++)
            ascmc[i] = 0.0;
          if (hsys == 'I')
            ascmc[9] = 23.0;
          retc = swe_houses_armc_ex2(armc, geolat, eps, hsys, cusp, ascmc,
                                     NULL, NULL, NULL);
          printf("H %.17g %.17g %.17g %c %d %d",
                 armc, geolat, eps, (char)hsys, ito, retc);
          for (i = 0; i <= ito; i++)
            printf(" %.17g", cusp[i]);
          for (i = 0; i < 10; i++)
            printf(" %.17g", ascmc[i]);
          printf("\n");
        }
      }
    }
  }
  return 0;
}
