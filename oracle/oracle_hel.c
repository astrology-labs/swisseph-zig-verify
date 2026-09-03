/* Oracle for the swehel public API.
 * Deterministic corpus, one line per case, doubles as %.17g.
 * Links the REAL swehel.c + swecl.c + sweph machinery; ../ephe set at start.
 * NOTE: swehel.c contains two live debug printf("hallo -2\n") calls in
 * time_optimum_visibility() — they fire when the search ends at the
 * photopic/scotopic boundary and would corrupt the corpus. They are
 * #ifndef'd out here via -DSWEHEL_ORACLE (see the sed-free approach:
 * we compile swehel.c with -DHALLO_NEUTER and patch at the end).
 * Actually simplest: we redirect them by defining printf away? No —
 * we simply post-filter corpus lines: 'hallo' never appears on case lines
 * because those printfs emit their own line. The Zig tester ignores
 * non-case lines (unknown kinds are skipped). So NO source change needed.
 * Kind tokens:
 *   g  swe_vis_limit_mag(tjdut, dgeo, datm, dobs, name, helflag)
 *        -> retval + dret[8] + serr   (name mutated to lowercase)
 *   a  swe_topo_arcus_visionis(tjdut, dgeo, datm, dobs, helflag, mag,
 *        azi_obj, alt_obj, azi_sun, azi_moon, alt_moon) -> retval + dret[1]
 *   n  swe_heliacal_angle(same minus alt_obj) -> retval + dret[3]
 *   f  swe_heliacal_pheno_ut(JDNDaysUT, dgeo, datm, dobs, name, TypeEvent,
 *        helflag) -> retval + darr[28] + serr
 *   h  swe_heliacal_ut(JDNDaysUTStart, dgeo, datm, dobs, name, TypeEvent,
 *        helflag) -> retval + dret[3] + serr
 * Compile:
 *   cc -g -O0 -ffp-contract=off -I.. oracle_hel.c swehel.o swecl.o sweph.o \
 *      swejpl.o swemplan.o swemmoon.o swephlib.o swedate.o swehouse.o -lm
 */
#include <stdio.h>
#include <string.h>
#include "swephexp.h"


static void pr_serr(const char *serr) {
  const char *p;
  if (serr == NULL) return;
  printf(" serr='");
  for (p = serr; *p; p++) {
    if (*p == '\n') printf("\\n");
    else putchar(*p);
  }
  /* no closing quote: caller prints it before the newline */
}

static void pg(double x) { printf(" %.17g", x); }

/* the oracle's own Swed-like state is inside the C library globals; the
 * corpus replays state changes in the same order in the Zig checker */

int main(void) {
  char serr[AS_MAXCH];
  char name[AS_MAXCH];
  double dgeo[3], datm[4], dobs[6], dret[8], darr[40], dang[3];
  double tjdut;
  int retval, i;

  swe_set_ephe_path("../ephe");

  /* dgeo sites: Berlin, New York, polar (-> circumpolar errors),
   * equator, high altitude */
  double sites[][3] = {
    {13.5, 52.5, 40}, {-74.0, 40.7, 10}, {15, 70, 0},
    {0, 0, 0}, {180, -33.9, 1200},
  };
  /* atmospheric variants: default (0), standard, humid, dry, explicit VR */
  double atms[][4] = {
    {0, 0, 0, 0},
    {1013.25, 15, 40, 0},
    {1013.25, 25, 80, 0},
    {980, 5, 20, 0},
    {1013.25, 15, 40, 40},
  };
  /* observer variants: default, young, old, with optics */
  double obss[][6] = {
    {0, 0, 0, 0, 0, 0},
    {23, 1, 0, 0, 0, 0},
    {65, 0.8, 0, 0, 0, 0},
    {30, 1.2, 1, 1, 50, 0.8},
  };
  const char *names[] = {"Venus", "MERCURY", "Mars", "Jupiter", "Sirius",
			 "moon", "Saturn", "Aldebaran"};
  int helflags[] = {SEFLG_SWIEPH,
		    SEFLG_SWIEPH | SE_HELFLAG_HIGH_PRECISION,
		    SEFLG_MOSEPH,
		    SEFLG_SWIEPH | SE_HELFLAG_VISLIM_PHOTOPIC,
		    SEFLG_SWIEPH | SE_HELFLAG_VISLIM_SCOTOPIC,
		    SEFLG_SWIEPH | SE_HELFLAG_VISLIM_DARK,
		    SEFLG_SWIEPH | SE_HELFLAG_VISLIM_NOMOON,
		    SEFLG_SWIEPH | SE_HELFLAG_OPTICAL_PARAMS,
		    SEFLG_SWIEPH | SE_HELFLAG_AVKIND_VR,
		    SEFLG_SWIEPH | SE_HELFLAG_AVKIND_PTO,
		    SEFLG_SWIEPH | SE_HELFLAG_AVKIND_MIN7,
		    SEFLG_SWIEPH | SE_HELFLAG_AVKIND_MIN9};
  double duts[] = {2451544.5, 2451600.5, 2461000.5, 2415020.0};

  /* --- sweep 1: swe_vis_limit_mag ---
   * sites x dates x names x helflags x atm/obs combos (subsampled) */
  int s, d, n, f, a, o;
  for (s = 0; s < 5; s++)
    for (d = 0; d < 4; d++)
      for (n = 0; n < 8; n++)
	for (f = 0; f < 12; f++) {
	  /* rotate atm/obs combos deterministically */
	  a = (d + n + f) % 5;
	  o = (s + n + f) % 4;
	  for (i = 0; i < 4; i++) dgeo[i < 3 ? i : 0] = i < 3 ? sites[s][i] : dgeo[2];
	  dgeo[0] = sites[s][0]; dgeo[1] = sites[s][1]; dgeo[2] = sites[s][2];
	  for (i = 0; i < 4; i++) datm[i] = atms[a][i];
	  for (i = 0; i < 6; i++) dobs[i] = obss[o][i];
	  strcpy(name, names[n]);
	  memset(serr, 0, sizeof(serr));
	  for (i = 0; i < 8; i++) dret[i] = 0;
	  retval = swe_vis_limit_mag(duts[d], dgeo, datm, dobs, name,
				     helflags[f], dret, serr);
	  printf("g %.17g %d %d %d %d '%s' -> %d", duts[d], s, a, o,
		 helflags[f], names[n], retval);
	  for (i = 0; i < 8; i++) pg(dret[i]);
	  pr_serr(serr);
	  printf("'\n");
	}

  /* --- sweep 2: swe_topo_arcus_visionis ---
   * direct inputs, no object lookup: sites x dates x mags x azis */
  double mags[] = {-1.5, 0.5, 2.0};
  double azi_objs[] = {90, 270};
  double alt_objs[] = {2, 8};
  double azi_suns[] = {100, 280};
  double azi_moons[] = {60, 200};
  double alt_moons[] = {-5, 15};
  for (s = 0; s < 5; s++)
    for (d = 0; d < 4; d++)
      for (n = 0; n < 3; n++)
	for (f = 0; f < 4; f++) {
	  a = (d + n + f) % 5;
	  o = (s + n + f) % 4;
	  dgeo[0] = sites[s][0]; dgeo[1] = sites[s][1]; dgeo[2] = sites[s][2];
	  for (i = 0; i < 4; i++) datm[i] = atms[a][i];
	  for (i = 0; i < 6; i++) dobs[i] = obss[o][i];
	  memset(serr, 0, sizeof(serr));
	  retval = swe_topo_arcus_visionis(duts[d], dgeo, datm, dobs,
					   helflags[f], mags[n],
					   azi_objs[f % 2], alt_objs[f % 2],
					   azi_suns[f % 2], azi_moons[f % 2],
					   alt_moons[f % 2], &dret[0], serr);
	  printf("a %.17g %d %d %d %d %.17g %.17g %.17g %.17g %.17g %.17g -> %d",
		 duts[d], s, a, o, helflags[f], mags[n],
		 azi_objs[f % 2], alt_objs[f % 2], azi_suns[f % 2],
		 azi_moons[f % 2], alt_moons[f % 2], retval);
	  pg(dret[0]);
	  pr_serr(serr);
	  printf("'\n");
	}

  /* --- sweep 3: swe_heliacal_angle --- */
  for (s = 0; s < 3; s++)
    for (d = 0; d < 4; d++)
      for (n = 0; n < 3; n++)
	for (f = 0; f < 4; f++) {
	  a = (d + n + f) % 5;
	  o = (s + n + f) % 4;
	  dgeo[0] = sites[s][0]; dgeo[1] = sites[s][1]; dgeo[2] = sites[s][2];
	  for (i = 0; i < 4; i++) datm[i] = atms[a][i];
	  for (i = 0; i < 6; i++) dobs[i] = obss[o][i];
	  memset(serr, 0, sizeof(serr));
	  retval = swe_heliacal_angle(duts[d], dgeo, datm, dobs,
				      helflags[f], mags[n],
				      azi_objs[f % 2], azi_suns[f % 2],
				      azi_moons[f % 2], alt_moons[f % 2],
				      dang, serr);
	  printf("m %.17g %d %d %d %d %.17g %.17g %.17g %.17g %.17g -> %d",
		 duts[d], s, a, o, helflags[f], mags[n],
		 azi_objs[f % 2], azi_suns[f % 2], azi_moons[f % 2],
		 alt_moons[f % 2], retval);
	  for (i = 0; i < 3; i++) pg(dang[i]);
	  pr_serr(serr);
	  printf("'\n");
	}

  /* --- sweep 4: swe_heliacal_pheno_ut --- */
  int types[] = {1, 2, 3, 4};
  for (s = 0; s < 3; s++)
    for (d = 0; d < 4; d++)
      for (n = 0; n < 4; n++)
	for (f = 0; f < 4; f++)
	  for (int t = 0; t < 4; t++) {
	    a = (d + n + f + t) % 5;
	    o = (s + n + f) % 4;
	    dgeo[0] = sites[s][0]; dgeo[1] = sites[s][1]; dgeo[2] = sites[s][2];
	    for (i = 0; i < 4; i++) datm[i] = atms[a][i];
	    for (i = 0; i < 6; i++) dobs[i] = obss[o][i];
	    strcpy(name, names[n]);
	    memset(serr, 0, sizeof(serr));
	    for (i = 0; i < 40; i++) darr[i] = 0;
	    retval = swe_heliacal_pheno_ut(duts[d], dgeo, datm, dobs, name,
					   types[t], helflags[f], darr, serr);
	    printf("f %.17g %d %d %d %d %d '%s' -> %d", duts[d], s, a, o,
		   helflags[f], types[t], names[n], retval);
	    for (i = 0; i < 28; i++) pg(darr[i]);
	    pr_serr(serr);
	    printf("'\n");
	  }

  /* --- sweep 5: swe_heliacal_ut --- event search (expensive: keep small) */
  int htypes[] = {1, 2, 3, 4};
  double hduts[] = {2451544.5, 2461000.5};
  int hflags[] = {SEFLG_SWIEPH, SEFLG_SWIEPH | SE_HELFLAG_AVKIND_VR,
		  SEFLG_SWIEPH | SE_HELFLAG_AVKIND_PTO,
		  SEFLG_SWIEPH | SE_HELFLAG_AVKIND_MIN7,
		  SEFLG_SWIEPH | SE_HELFLAG_AVKIND_MIN9,
		  SEFLG_SWIEPH | SE_HELFLAG_HIGH_PRECISION};
  int hnames[] = {1, 3, 4, 5}; /* Venus, Mars, Jupiter, Sirius */
  for (s = 0; s < 2; s++)
    for (d = 0; d < 2; d++)
      for (n = 0; n < 4; n++)
	for (f = 0; f < 6; f++)
	  for (int t = 0; t < 4; t++) {
	    a = 1; o = 0;
	    dgeo[0] = sites[s][0]; dgeo[1] = sites[s][1]; dgeo[2] = sites[s][2];
	    for (i = 0; i < 4; i++) datm[i] = atms[a][i];
	    for (i = 0; i < 6; i++) dobs[i] = obss[o][i];
	    strcpy(name, names[hnames[n]]);
	    memset(serr, 0, sizeof(serr));
	    for (i = 0; i < 10; i++) dret[i] = 0;
	    retval = swe_heliacal_ut(hduts[d], dgeo, datm, dobs, name,
				     htypes[t], hflags[f], dret, serr);
	    printf("h %.17g %d %d %d %d %d '%s' -> %d", hduts[d], s, a, o,
		   hflags[f], htypes[t], names[hnames[n]], retval);
	    for (i = 0; i < 3; i++) pg(dret[i]);
	    pr_serr(serr);
	    printf("'\n");
	    fflush(stdout);
	  }

  (void) tjdut;
  return 0;
}
