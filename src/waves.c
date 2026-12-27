#include "waves.h"

#include <math.h>
#include <string.h>

/* Not implemented yet: every water is refused, so every check against theory fails. */
int waves_init(Waves *w, WavesWater water)
{
    memset(w, 0, sizeof *w);
    w->dt = NAN * water.depth;
    return -1;
}

void waves_step(Waves *w) { w->time += w->dt; }
double waves_energy(const Waves *w) { return NAN * w->dx; }
double waves_mode(const Waves *w, int number) { return NAN * w->dx * number; }
double waves_speed(const WavesWater *water, int number) { return NAN * water->depth * number; }
