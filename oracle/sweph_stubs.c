#include "swephexp.h"
#include "sweph.h"
/* stubs for sweph.c refs into swehouse/swehel code not under test */
double swi_armc_to_mc(double armc, double eps) {
  (void)armc; (void)eps;
  return 0.0; /* never called: no sidereal in corpus */
}
